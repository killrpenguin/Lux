#include "Window.hpp"
#include "Editor.hpp"
#include "EventManager.hpp"

#include <GLFW/glfw3.h>

#include <stdexcept>

namespace LuxEditor {

    Window::Window( const std::string& app_name, const Width _width, const Height _height )
        : width{ _width }, height{ _height } {
        constexpr static int MAJOR_VER{ 4 };
        constexpr static int MINOR_VER{ 6 };

        // Set this callback before calling glfwInit() to capture better error information on
        // failure.
        glfwSetErrorCallback( GLFWErrorCallback );

        if ( glfwInit() == GLFW_FALSE ) { throw std::runtime_error( "Failed to initialize GLFW" ); }

        glfwWindowHint( GLFW_CONTEXT_VERSION_MAJOR, MAJOR_VER );
        glfwWindowHint( GLFW_CONTEXT_VERSION_MINOR, MINOR_VER );
        glfwWindowHint( GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE );
        glfwWindowHint( GLFW_RESIZABLE, GLFW_TRUE );

        glfwWindowHint( GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE );

        main_scale = ImGui_ImplGlfw_GetContentScaleForMonitor( glfwGetPrimaryMonitor() );

        window = glfwCreateWindow(
            static_cast< int >( main_scale * static_cast< float >( width() ) ),
            static_cast< int >( main_scale * static_cast< float >( _height() ) ), app_name.c_str(),
            nullptr, nullptr );

        if ( window == nullptr ) { throw std::runtime_error( "Failed to create GLFW window." ); }

        glfwMakeContextCurrent( window );
        glfwSwapInterval( 1 );

        glfwSetFramebufferSizeCallback( window, FramebufferResizeCallback );
        glfwSetWindowSizeCallback( window, WindowResizeCallback );
        glfwSetKeyCallback( window, KeyCallback );
        glfwSetMouseButtonCallback( window, MouseButtonCallback );
        glfwSetCursorPosCallback( window, MousePositionCallback );
        glfwSetCharCallback( window, CharCallback );

        if ( gladLoadGL( glfwGetProcAddress ) == 0 ) {
            throw std::runtime_error( std::string( "Failed to initialize GLAD." ) );
        }

        glEnable( GL_DEBUG_OUTPUT );
        glEnable( GL_DEBUG_OUTPUT_SYNCHRONOUS );
        glDebugMessageCallback( Window::GLDebugMessageCallback, nullptr );

        width  = _width;
        height = _height;

        if ( const auto val = CreateFramebuffer(); !val.has_value() ) {
            throw std::runtime_error( val.error() );
        }
    }

    Window::~Window() {
        if ( window != nullptr ) {
            glfwDestroyWindow( window );
            window = nullptr;
        }
        glfwTerminate();
    }

    auto Window::Active() noexcept -> bool {
        glfwPollEvents();
        return glfwWindowShouldClose( window ) == GLFW_FALSE;
    }

    auto Window::MainScale() const noexcept -> float {
        return main_scale;
    }

    auto Window::HasWindowResized() noexcept -> bool {
        const bool resized{ window_resized };
        window_resized = false;
        return resized;
    }

    auto Window::CreateFramebuffer() noexcept -> std::expected< void, std::string > {
        GLuint FBO{};
        GLuint RBO{};
        GLuint texture_id{};

        glGenFramebuffers( 1, &FBO );
        glBindFramebuffer( GL_FRAMEBUFFER, FBO );

        glGenTextures( 1, &texture_id );
        glBindTexture( GL_TEXTURE_2D, texture_id );
        glTexImage2D(
            GL_TEXTURE_2D, 0, GL_RGB, width(), height(), 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
        glFramebufferTexture2D(
            GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture_id, 0 );

        glGenRenderbuffers( 1, &RBO );
        glBindRenderbuffer( GL_RENDERBUFFER, RBO );
        glRenderbufferStorage( GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width(), height() );
        glFramebufferRenderbuffer(
            GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, RBO );

        if ( glCheckFramebufferStatus( GL_FRAMEBUFFER ) != GL_FRAMEBUFFER_COMPLETE ) {
            return std::unexpected( " The Framebuffer is not complete." );
        }

        glBindFramebuffer( GL_FRAMEBUFFER, 0 );
        glBindTexture( GL_TEXTURE_2D, 0 );
        glBindRenderbuffer( GL_RENDERBUFFER, 0 );
        frame_buffer = { .fbo = FBO, .rbo = RBO, .texture_id = texture_id };

        return {};
    }

    auto Window::RescaleFramebuffer() const noexcept -> void {
        glBindFramebuffer( GL_FRAMEBUFFER, frame_buffer.fbo );
        glBindTexture( GL_TEXTURE_2D, frame_buffer.texture_id );
        glTexImage2D(
            GL_TEXTURE_2D, 0, GL_RGB, width(), height(), 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr );

        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
        glFramebufferTexture2D(
            GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, frame_buffer.texture_id, 0 );

        glBindRenderbuffer( GL_RENDERBUFFER, frame_buffer.rbo );

        glRenderbufferStorage( GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width(), height() );

        glFramebufferRenderbuffer(
            GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, frame_buffer.rbo );

        glBindFramebuffer( GL_FRAMEBUFFER, 0 );
    }

    // NOLINTBEGIN
    void GLAPIENTRY Window::GLDebugMessageCallback(
        GLenum source, GLenum type, [[maybe_unused]] GLuint id, GLenum severity,
        [[maybe_unused]] GLsizei length, const GLchar* message,
        [[maybe_unused]] const void* userParam ) {
        const auto source_str = [source]() {
            switch ( source ) {
                case GL_DEBUG_SOURCE_API            : return "API";
                case GL_DEBUG_SOURCE_WINDOW_SYSTEM  : return "WINDOW SYSTEM";
                case GL_DEBUG_SOURCE_SHADER_COMPILER: return "SHADER COMPILER";
                case GL_DEBUG_SOURCE_THIRD_PARTY    : return "THIRD PARTY";
                case GL_DEBUG_SOURCE_APPLICATION    : return "APPLICATION";
                case GL_DEBUG_SOURCE_OTHER          : return "OTHER";
            }
            return "";
        }();

        const auto type_str = [type]() {
            switch ( type ) {
                case GL_DEBUG_TYPE_ERROR              : return "ERROR";
                case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: return "DEPRECATED_BEHAVIOR";
                case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR : return "UNDEFINED_BEHAVIOR";
                case GL_DEBUG_TYPE_PORTABILITY        : return "PORTABILITY";
                case GL_DEBUG_TYPE_PERFORMANCE        : return "PERFORMANCE";
                case GL_DEBUG_TYPE_MARKER             : return "MARKER";
                case GL_DEBUG_TYPE_OTHER              : return "OTHER";
            }
            return "";
        }();

        const auto severity_str = [severity]() {
            switch ( severity ) {
                case GL_DEBUG_SEVERITY_NOTIFICATION: return "NOTIFICATION";
                case GL_DEBUG_SEVERITY_LOW         : return "LOW";
                case GL_DEBUG_SEVERITY_MEDIUM      : return "MEDIUM";
                case GL_DEBUG_SEVERITY_HIGH        : return "HIGH";
            }
            return "";
        }();
        fmt::println(
            std::cerr, "GL CALLBACK: {}\n\tSource: {}\n\tType: {}\n\tSeverity: {}\n\tMessage: {}\n",
            ( type == GL_DEBUG_TYPE_ERROR ? "\n\t** GL ERROR **" : "" ), source_str, type_str,
            severity_str, message );
    }

    void Window::GLFWErrorCallback( int error_code, const char* description ) {
        fmt::println(
            std::cerr, "** GLFW INTERNAL ERROR ** \n\t ErrorCode: {}\n\t Description: {}",
            error_code, description );
    }

    void Window::FramebufferResizeCallback( GLFWwindow* window, int width, int height ) {
        Editor::EventQueue* event_system{ static_cast< Editor::EventQueue* >(
            glfwGetWindowUserPointer( window ) ) };

        const std::array events{ EventVariant{ WindowResize{ width, height } },
                                 EventVariant{ FramebufferResize{} }, EventVariant{ Render{} } };

        event_system->push_range( events );
    }

    void Window::WindowResizeCallback( GLFWwindow* window, int width, int height ) {
        Editor::EventQueue* event_system{ static_cast< Editor::EventQueue* >(
            glfwGetWindowUserPointer( window ) ) };

        const std::array events{ EventVariant{ WindowResize{ width, height } },
                                 EventVariant{ FramebufferResize{} }, EventVariant{ Render{} } };

        event_system->push_range( events );
    }

    void Window::KeyCallback(
        GLFWwindow* window, int key, [[maybe_unused]] int scancode, int action,
        [[maybe_unused]] int mods ) {
        if ( action != GLFW_RELEASE ) { return; }

        Editor::EventQueue* event_system{ static_cast< Editor::EventQueue* >(
            glfwGetWindowUserPointer( window ) ) };

        if ( key == GLFW_KEY_ESCAPE ) {
            event_system->push( EventVariant{ Quit{} } );
            return;
        }

        const std::array rng{
            EventVariant{ Keypress{ key, action } },
            EventVariant{ Render{} },
        };

        event_system->push_range( rng );
    }

    void Window::MousePositionCallback( GLFWwindow* window, double xpos, double ypos ) {
        Editor::EventQueue* event_system{ static_cast< Editor::EventQueue* >(
            glfwGetWindowUserPointer( window ) ) };

        event_system->emplace( EventVariant{ MousePosition{} } );
    }

    void Window::MouseButtonCallback(
        GLFWwindow* window, [[maybe_unused]] int button, [[maybe_unused]] int action,
        [[maybe_unused]] int mods ) {
        Editor::EventQueue* event_system{ static_cast< Editor::EventQueue* >(
            glfwGetWindowUserPointer( window ) ) };

        const std::array rng{
            EventVariant{ MouseButton{ button, action } },
            EventVariant{ Render{} },
        };

        event_system->push_range( rng );
    }

    void Window::CharCallback( GLFWwindow* window, unsigned int codepoint ) {
        Editor::EventQueue* event_system{ static_cast< Editor::EventQueue* >(
            glfwGetWindowUserPointer( window ) ) };

        const std::array rng{
            EventVariant{ Char{} },
            EventVariant{ Render{} },
        };

        event_system->push_range( rng );
    }
    // NOLINTEND
}; // namespace LuxEditor

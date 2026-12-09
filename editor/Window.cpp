#include "Window.hpp"
#include "Editor.hpp"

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

        glfwSetWindowUserPointer( window, this );

        glfwMakeContextCurrent( window );
        glfwSwapInterval( 1 );

        glfwSetFramebufferSizeCallback( window, FramebufferResizeCallback );
        glfwSetWindowSizeCallback( window, WindowResizeCallback );
        glfwSetKeyCallback( window, KeyCallback );

        if ( gladLoadGL( glfwGetProcAddress ) == 0 ) {
            throw std::runtime_error( std::string( "Failed to initialize GLAD." ) );
        }

        glEnable( GL_DEBUG_OUTPUT );
        glEnable( GL_DEBUG_OUTPUT_SYNCHRONOUS );
        glDebugMessageCallback( Window::GLDebugMessageCallback, nullptr );

        width  = _width;
        height = _height;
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
        auto* tmp{ static_cast< Editor* >( glfwGetWindowUserPointer( window ) ) };

        auto* win = tmp->WindowPtr();

        win->width          = Width{ width };
        win->height         = Height{ height };
        win->window_resized = true;

        if ( win->framebuffer_resize_callback ) {
            win->framebuffer_resize_callback( win->WindowWidth(), win->WindowHeight() );
        } else {
            fmt::println( std::cerr, "Framebuffer callback unset." );
        }
    }

    void Window::WindowResizeCallback( GLFWwindow* window, int width, int height ) {
        auto* tmp{ static_cast< Editor* >( glfwGetWindowUserPointer( window ) ) };
        auto* win = tmp->WindowPtr();

        win->width          = Width{ width };
        win->height         = Height{ height };
        win->window_resized = true;

        if ( win->window_resize_callback ) {
            win->window_resize_callback( win->WindowWidth(), win->WindowHeight() );
        } else {
            fmt::println( std::cerr, "Resize callback  unset." );
        }
    }

    void Window::KeyCallback(
        GLFWwindow* window, int key, [[maybe_unused]] int scancode, int action,
        [[maybe_unused]] int mods ) {
        Editor* tmp{ static_cast< Editor* >( glfwGetWindowUserPointer( window ) ) };
        auto* win = tmp->WindowPtr();

        if ( win->keyboard_callback ) {
            win->keyboard_callback( key, ( action != GLFW_RELEASE ) );
        } else {
            fmt::println( std::cerr, "Keyboard callback unset." );
        }
    }

    // NOLINTEND
}; // namespace LuxEditor

#pragma once

// clang-format off
#include "glad/gl.h"
#include <GLFW/glfw3.h>
// clang-format on

#include <fmt/core.h>
#include <fmt/ostream.h>

#include <expected>
#include <string>
#include <utility>

namespace LuxEditor {
    namespace detail_concepts {
        template < typename T >
        concept StrictCompareToInt = requires( int MyVal, T other ) {
            { MyVal <=> other } -> std::same_as< std::strong_ordering >;
        };

        template < typename T >
        concept NonNarrowingToInt = requires( T val ) { int{ val }; };
    } // namespace detail_concepts

    struct Width {
        int val{ 0 };

        template < detail_concepts::NonNarrowingToInt T >
        explicit constexpr Width( T inner ) noexcept
            : val{ inner } {};

        template < detail_concepts::StrictCompareToInt T >
        constexpr auto operator<=>( const T& other ) const {
            return val <=> other;
        }

        template < typename Self > auto operator()( this Self&& self ) {
            return std::forward< Self >( self ).val;
        }
    };

    struct Height {
        int val{ 0 };

        template < detail_concepts::NonNarrowingToInt T >
        explicit constexpr Height( T inner ) noexcept
            : val{ inner } {};

        template < detail_concepts::StrictCompareToInt T >
        auto operator<=>( const T& other ) const {
            return val <=> other;
        }

        template < typename Self > auto operator()( this Self&& self ) {
            return std::forward< Self >( self ).val;
        }
    };

    struct Framebuffer {
        GLuint fbo{};
        GLuint rbo{};
        GLuint texture_id{};
    };

    class Window {
      private:
        GLFWwindow* window{ nullptr };
        Framebuffer frame_buffer{};

        constexpr static std::string GLSL_Version{ "#version 460" };

        float main_scale{ 0.0F };

        Width width{ 0 };
        Height height{ 0 };

        bool window_resized{ false };

        /**
         * @brief Static callback for OpenGL error message callback.
         * @param source The source of the debug message (e.g., GL_DEBUG_SOURCE_API,
         * GL_DEBUG_SOURCE_SHADER_COMPILER).
         * @param type The type of the debug message.
         * @param id A unique ID number for the specific message.
         * @param severity The severity of the message (e.g., GL_DEBUG_SEVERITY_HIGH,
         * GL_DEBUG_SEVERITY_NOTIFICATION).
         * @param length The length of the message string.
         * @param message A pointer to a C-style string containing the debug message description.
         * @param userParam The user-supplied pointer that was originally passed to
         * glDebugMessageCallback.
         */
        static void GLAPIENTRY GLDebugMessageCallback(
            GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length,
            const GLchar* message, const void* userParam );

        /**
         * @brief Static callback for GLFW internal error callback.
         * @param error_code A GLFW error code.
         * @param description A UTF-8 encoded string describing the error.
         */
        static void GLFWErrorCallback( int error_code, const char* description );

        /**
         * @brief Static callback for GLFW framebuffer resize events.
         * @param window The GLFW window.
         * @param width The new width.
         * @param height The new height.
         */
        static void FramebufferResizeCallback( GLFWwindow* window, int width, int height );

        /**
         * @brief Static callback for GLFW window resize events.
         * @param window The GLFW window.
         * @param width The new width.
         * @param height The new height.
         */
        static void WindowResizeCallback( GLFWwindow* window, int width, int height );

        /**
         * @brief Static callback for GLFW keyboard events.
         * @param window The GLFW window.
         * @param key The key that was pressed or released.
         * @param scancode The system-specific scancode of the key.
         * @param action The action (GLFW_PRESS, GLFW_RELEASE, or GLFW_REPEAT).
         * @param mods The modifier keys that were held down.
         */
        static void KeyCallback( GLFWwindow* window, int key, int scancode, int action, int mods );

        /**
         * @brief Static callback for GLFW mouse position events.
         * @param window The GLFW window.
         * @param xpos The x-coordinate of the cursor.
         * @param ypos The y-coordinate of the cursor.
         */
        static void MousePositionCallback( GLFWwindow* window, double xpos, double ypos );

        /**
         * @brief Static callback for GLFW mouse button events.
         * @param window The GLFW window.
         * @param button The mouse button that was pressed or released.
         * @param action The action (GLFW_PRESS or GLFW_RELEASE).
         * @param mods The modifier keys that were held down.
         */
        static void MouseButtonCallback( GLFWwindow* window, int button, int action, int mods );

        /**
         * @brief Static callback for GLFW char events.
         * @param window The GLFW window.
         * @param codepoint The UTF-8 character generated.
         */
        static void CharCallback( GLFWwindow* window, unsigned int codepoint );

      public:
        Window() noexcept = default;
        Window(
            const std::string& app_name, const Width _width = Width{ 800 },
            const Height _height = Height{ 600 } );

        /**
         * @brief Destructor.
         */
        ~Window();

        Window( const Window& )                = default;
        Window( Window&& ) noexcept            = default;
        Window& operator=( const Window& )     = default;
        Window& operator=( Window&& ) noexcept = default;

        /**
         * @brief Process platform events.
         * @return True if the application should continue running, false if it should exit.
         */
        auto Active() noexcept -> bool;

        /**
         * @brief Get the ImGui calculated main scale.
         * @return The main scale calculated with ImGui_ImplGlfw_GetContentScaleForMonitor..
         */
        auto MainScale() const noexcept -> float;

        /**
         * @brief Check if the window has been resized.
         * @return True if the window has been resized, false otherwise.
         */
        auto HasWindowResized() noexcept -> bool;

        /**
         * @brief Initialize a Framebuffer, render buffer and default texture for the window.
         */
        auto CreateFramebuffer() noexcept -> std::expected< void, std::string >;

        /**
         * @brief Rescale the framebuffers texture and render buffer data.
         * @param width The new width.
         * @param height The new height.
         */
        auto RescaleFramebuffer() const noexcept -> void;

        /**
         * @brief Use the GLFWSetWindowUserPointer() function on the given T*.
         * @param ptr The pointer to use in the function.
         */
        template < typename T > constexpr auto SetWindowUserPtr( T* ptr ) noexcept -> void {
            glfwSetWindowUserPointer( window, ptr );
        }

        /**
         * @brief Set the window title.
         * @param title The new window title.
         */
        constexpr auto SetWindowTitle( const std::string& title ) noexcept -> void {
            if ( window != nullptr ) { glfwSetWindowTitle( window, title.c_str() ); }
        }

        /**
         * @brief Get the GLFW window.
         * @return The GLFW window.
         */
        constexpr auto GLFWWindowPtr() const noexcept -> GLFWwindow* {
            return window;
        }

        /**
         * @brief Set the GLFW window height.
         */
        template < typename T = int >
        constexpr auto SetWindowHeight( const T new_height ) noexcept -> void {
            height = Height( new_height );
        }

        /**
         * @brief Set the GLFW window width.
         */
        template < typename T = int >
        constexpr auto SetWindowWidth( const T new_width ) noexcept -> void {
            width = Width( new_width );
        }

        /**
         * @brief Set the window resize flag.
         */
        constexpr auto SetWindowResized( const bool resize = true ) noexcept -> void {
            window_resized = resize;
        }

        /**
         * @brief Get the GLFW window height.
         * @return The window height.
         */
        constexpr auto WindowHeight() const noexcept -> Height {
            return height;
        }

        /**
         * @brief Get the GLFW window width.
         * @return The window width.
         */
        constexpr auto WindowWidth() const noexcept -> Width {
            return width;
        }

        /**
         * @brief Get the GLSL version from the OpenGL context.
         * @return The shader version.
         */
        constexpr auto static GLSLVersion() noexcept -> const char* {
            // TODO: use glGetString(GL_SHADING_LANGUAGE_VERSION) instead of hard coding it.
            return GLSL_Version.c_str();
        }

        /**
         * @brief Get a reference to the windows render target.
         * @return A constant reference to the object.
         */
        constexpr auto Framebuffer() const noexcept [[clang::lifetimebound]] -> const Framebuffer& {
            return frame_buffer;
        }
    };

} // namespace LuxEditor

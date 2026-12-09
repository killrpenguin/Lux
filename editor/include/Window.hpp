#pragma once

// clang-format off
#include "glad/gl.h"
#include <GLFW/glfw3.h>
// clang-format on

#include <fmt/core.h>
#include <fmt/ostream.h>

#include <functional>
#include <string>
#include <utility>

namespace LuxEditor {
    template < typename T >
    concept StrictCompareToInt = requires( int MyVal, T other ) {
        { MyVal <=> other } -> std::same_as< std::strong_ordering >;
    };
    struct Width {
        int val{ 0 };

        template < typename T >
            requires std::same_as< T, int >
        explicit constexpr Width( T inner ) noexcept
            : val{ inner } {};

        template < StrictCompareToInt T > auto operator<=>( const T& other ) const {
            return val <=> other;
        }

        template < typename Self > auto operator()( this Self&& self ) {
            return std::forward< Self >( self ).val;
        }
    };

    struct Height {
        int val{ 0 };

        template < typename T >
            requires std::same_as< T, int >
        explicit constexpr Height( T inner ) noexcept
            : val{ inner } {};

        template < StrictCompareToInt T > auto operator<=>( const T& other ) const {
            return val <=> other;
        }

        template < typename Self > auto operator()( this Self&& self ) {
            return std::forward< Self >( self ).val;
        }
    };

    class Window {
      private:
        GLFWwindow* window{ nullptr };

        constexpr static std::string GLSL_Version{ "#version 460" };

        float main_scale{ 0.0F };

        Width width{ 0 };
        Height height{ 0 };

        bool window_resized{ false };

        std::function< void( Width, Height ) > framebuffer_resize_callback;
        std::function< void( Width, Height ) > window_resize_callback;
        std::function< void( std::uint32_t, bool ) > keyboard_callback;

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
         * @brief Use the GLFWSetWindowUserPointer() function on the given T*.
         * @param ptr The pointer to use in the function.
         */
        template < typename T > constexpr auto SetWindowUserPtr( T* ptr ) noexcept -> void {
            glfwSetWindowUserPointer( window, ptr );
        }

        /**
         * @brief Set a callback for window resize events.
         * @param callback The callback function to be called when the window is resized.
         */
        constexpr auto SetFramebufferResizeCallback(
            std::function< void( Width, Height ) > callback ) noexcept -> void {
            framebuffer_resize_callback = std::move( callback );
        }

        /**
         * @brief Set a callback for window resize events.
         * @param callback The callback function to be called when the window is resized.
         */
        constexpr auto SetWindowResizeCallback(
            std::function< void( Width, Height ) > callback ) noexcept -> void {
            window_resize_callback = std::move( callback );
        }

        /**
         * @brief Set a callback for keyboard input events.
         * @param callback The callback function to be called when keyboard input is received.
         */
        constexpr auto SetKeyboardCallback(
            std::function< void( std::uint32_t, bool ) > callback ) noexcept -> void {
            keyboard_callback = std::move( callback );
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
        constexpr auto WindowPtr() const noexcept -> GLFWwindow* {
            return window;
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
    };

} // namespace LuxEditor

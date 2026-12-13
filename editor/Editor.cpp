#include "Editor.hpp"
#include "EventManager.hpp"
#include "Renderer.hpp"
#include "Window.hpp"

#include <cassert>
#include <chrono>
#include <memory>
#include <memory_resource>
#include <ranges>
#include <stdexcept>
#include <utility>
#include <variant>

namespace LuxEditor {
    Editor::Editor( const std::string& win_title )
        : window{ std::make_unique< Window >( win_title ) },
          renderer{ std::make_unique< Renderer >( window->GLSLVersion() ) } {
        if ( window == nullptr ) { throw std::runtime_error( "Invalid window pointer." ); }

        if ( renderer == nullptr ) { throw std::runtime_error( "Invalid renderer pointer." ); }

        CalculateRenderTime();

        ConfigureEditor();

        event_system = ConstructPMRQueue();

        window->SetWindowUserPtr< EventQueue >( &this->event_system );
    }

    auto Editor::WindowPtr() const noexcept CATCH_ATTR_LIFETIMEBOUND -> Window* {
        assert( window && "Editor: Window is a nullptr" );
        return window.get();
    }

    auto Editor::ConstructPMRQueue() -> EventQueue {
        constexpr std::size_t stack_buffer_size{ 2048 };
        std::array< std::byte, stack_buffer_size > stack_buffer{};
        std::pmr::monotonic_buffer_resource pool{
            stack_buffer.data(), stack_buffer.size(), std::pmr::null_memory_resource()
        }; // null_memory_resource() forbids heap fallback.

        std::pmr::deque< EventVariant > underlying_deque{ &pool };
        return std::queue< EventVariant, std::pmr::deque< EventVariant > >{ std::move(
            underlying_deque ) };
    }

    auto Editor::ConfigureEditor() -> void {
        assert( renderer && "Renderer is a nullptr" );
        assert( window && "Window is a nullptr" );

        // TODO: Set font or load a default.
        font_size = *renderer->CalcTextSize( "#" );

        char_advance = *Renderer::CharacterAdvance( font_size );

        constexpr std::size_t PaletteMax{ std::to_underlying( PaletteIndex::Max ) };
        constexpr std::size_t iota_start{ 0 };

        for ( const auto idx : std::views::iota( iota_start, PaletteMax ) ) {
            auto color         = ImGui::ColorConvertU32ToFloat4( palette_base.at( idx ) );
            color.w           *= ImGui::GetStyle().Alpha;
            palette.at( idx )  = ImGui::ColorConvertFloat4ToU32( color );
        }
    }

    auto Editor::Run() noexcept -> void {
        const std::string tmp_static_string{ "This is a line of text that represents repl input." };

        renderer->Render( delta_time, tmp_static_string );

        while ( window->Active() ) {
            delta_time = CalculateRenderTime();

            while ( !event_system.empty() ) {
                EventVariant event = event_system.front();
                std::visit(
                    [&]( auto&& arg ) {
                        using T = std::decay_t< decltype( arg ) >;
                        if constexpr ( std::is_same_v< Render, T > ) {
                            renderer->Render( delta_time, tmp_static_string );
                            return;
                        } else if constexpr ( std::is_same_v< Quit, T > ) {
                            QuitEvent();
                            return;
                        } else if constexpr ( std::is_same_v< WindowResize, T > ) {
                            ResizeEvent( ForwardCast< WindowResize >( arg ) );
                            return;
                        } else if constexpr ( std::is_same_v< Keypress, T > ) {
                            KeypressEvent( ForwardCast< Keypress >( arg ) );
                            return;
                        } else if constexpr ( std::is_same_v< MouseButton, T > ) {
                            MouseButtonEvent( ForwardCast< MouseButton >( arg ) );
                            return;
                        } else if constexpr ( std::is_same_v< Char, T > ) {
                            CharEvent( ForwardCast< Char >( arg ) );
                            return;
                        } else if constexpr ( std::is_same_v< MousePosition, T > ) {
                            MousePositionEvent( ForwardCast< MousePosition >( arg ) );
                            return;
                        } else if constexpr ( std::is_same_v< FramebufferResize, T > ) {
                            window->RescaleFramebuffer();
                        } else {
                            return;
                        }
                    },
                    event );
                event_system.pop();
            }
        }
    }
    auto Editor::QuitEvent() const noexcept -> void {
        glfwSetWindowShouldClose( window->GLFWWindowPtr(), GLFW_TRUE );
    }

    auto Editor::ResizeEvent( const WindowResize& window_event ) noexcept -> void {
        if ( window_event.height() <= 0 or window_event.width() <= 0 ) { return; }

        glViewport( 0, 0, window_event.width(), window_event.height() );

        window->SetWindowWidth( window_event.width );
        window->SetWindowHeight( window_event.height );
        window->SetWindowResized();

        renderer->HandleResize( window_event.width, window_event.height );
    }

    auto Editor::KeypressEvent( const Keypress& /*key_event*/ ) noexcept -> void {
        fmt::println( std::cerr, "Key event received." );
    }

    auto Editor::MouseButtonEvent( const MouseButton& /*click_event*/ ) noexcept -> void {
        fmt::println( std::cerr, "Mouse event received." );
    }

    auto Editor::CharEvent( const Char& /*char_event*/ ) noexcept -> void {
        fmt::println( std::cerr, " char event received." );
    }

    auto Editor::MousePositionEvent( const MousePosition& /*hover_event*/ ) noexcept -> void {
        // fmt::println( std::cerr, " hover event received." );
    }

    auto Editor::CalculateRenderTime() noexcept -> chrono::milliseconds {
        const std::uint64_t current_time{
            static_cast< uint64_t >( chrono::duration_cast< chrono::milliseconds >(
                                         chrono::steady_clock::now().time_since_epoch() )
                                         .count() ),
        };

        if ( last_frame_time == 0 ) {
            last_frame_time = current_time;

            constexpr int INITIAL{ 16 };

            return chrono::milliseconds( INITIAL );
        }

        const std::uint64_t delta{ current_time - last_frame_time };

        last_frame_time = current_time;

        return chrono::milliseconds( delta );
    }
} // namespace LuxEditor

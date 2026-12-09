#include "Editor.hpp"
#include "EventManager.hpp"
#include "Renderer.hpp"
#include "Window.hpp"

#include <cassert>
#include <chrono>
#include <memory>
#include <ranges>
#include <stdexcept>
#include <thread>
#include <utility>

namespace LuxEditor {
    Editor::Editor( const std::string& win_title )
        : window{ std::make_unique< Window >( win_title ) },
          renderer{ std::make_unique< Renderer >( window->GLSLVersion() ) } {
        if ( window == nullptr ) { throw std::runtime_error( "Invalid window pointer." ); }

        if ( renderer == nullptr ) { throw std::runtime_error( "Invalid renderer pointer." ); }

        window->SetWindowUserPtr< Editor >( this );

        window->SetWindowResizeCallback( [this]( const Width width, const Height height ) -> void {
            HandleResize( width, height );
        } );

        window->SetFramebufferResizeCallback(
            [this]( const Width width, const Height height ) -> void {
                HandleResize( width, height );
            } );

        window->SetKeyboardCallback( [this]( const std::uint32_t key, const bool pressed ) {
            this->HandleKeyInput( key, pressed );
        } );

        CalculateRenderTime();

        background_process = std::jthread( &EventSystem::ProcessEventsInBackground, &event_system );

        background_process.detach();

        ConfigureEditor();
    }

    Editor::~Editor() noexcept {
        event_system.quit();
    }

    auto Editor::WindowPtr() const noexcept CATCH_ATTR_LIFETIMEBOUND -> Window* {
        assert( window && "Editor: Window is a nullptr" );
        return window.get();
    }

    auto Editor::GLFWWindowPtr() const noexcept -> GLFWwindow* {
        assert( window && "Editor: Window is a nullptr" );
        return window->WindowPtr();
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
        while ( window->Active() ) {
            delta_time = CalculateRenderTime();

            renderer->Render( delta_time, tmp_static_string );
        }
    }

    auto Editor::HandleResize( const Width width, const Height height ) const noexcept -> void {
        if ( height <= 0 or width <= 0 ) { return; }

        glViewport( 0, 0, width(), height() );

        renderer->HandleResize( width, height );
    }

    auto Editor::HandleKeyInput( const std::uint32_t key, const bool /*pressed*/ ) noexcept
        -> void {
        if ( key == GLFW_KEY_ESCAPE ) {
            glfwSetWindowShouldClose( window->WindowPtr(), GLFW_TRUE );
        }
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

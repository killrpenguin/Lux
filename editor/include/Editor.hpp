#pragma once

#include "EventManager.hpp"
#include "Renderer.hpp"
#include "Window.hpp"

#include <array>
#include <chrono>
#include <deque>
// #include <memory_resource>
#include <queue>

namespace LuxEditor {
    enum class SelectionMode : std::uint8_t {
        Normal,
        Word,
        Line,
    };

    class Editor {
        using Line    = std::vector< Glyph >;
        using Lines   = std::vector< Line >;
        using Palette = std::array< ImU32, static_cast< unsigned >( PaletteIndex::Max ) >;

      public:
        using EventQueue = std::queue< EventVariant, std::pmr::deque< EventVariant > >;

      private:
        std::unique_ptr< Window > window;
        std::unique_ptr< Renderer > renderer;

        // static constexpr std::size_t stack_buffer_size{ sizeof( EventVariant ) * 64 };
        //  std::array< std::byte, stack_buffer_size > stack_buffer{};

        EventQueue event_system{};

        TimeDelta delta_time{ 0 };
        std::uint64_t last_frame_time{ 0 };

        float font_size{};
        float line_spacing{ 1.0F };
        Lines lines;

        // EditorState editor_state;
        // UndoBuffer undo_buffer;
        int undo_index{ 0 };
        int tab_size{ 4 };

        bool over_write{ false };
        bool read_only{ false };
        bool within_render{ false };
        bool scroll_to_cursor{ false };
        bool scroll_to_top{ false };
        bool text_changed{ false };

        bool cursor_position_changed{ false };

        float text_start{ 20.0F };
        int left_margin{ 10 };

        int color_range_min{};
        int color_range_max{};
        SelectionMode selection_mode{ SelectionMode::Normal };

        Palette palette_base{};
        Palette palette{};

        ImVec2 char_advance;
        Coordinates interactive_start{};
        Coordinates interactive_end{};
        bool check_comments{ true };
        float last_click{ -1.0F };

        auto static ConstructPMRQueue() -> EventQueue;

        template < typename Target, typename U >
        constexpr decltype( auto ) static ForwardCast( U&& arg ) {
            return static_cast< Target >( std::forward< U >( arg ) );
        }

        /**
         * @brief
         * @param
         */
        auto KeypressEvent( const Keypress& key_event ) noexcept -> void;

        /**
         * @brief
         * @param
         */
        auto ResizeEvent( const WindowResize& window_event ) noexcept -> void;

        /**
         * @brief
         * @param
         */
        auto CharEvent( const Char& char_event ) noexcept -> void;

        /**
         * @brief
         * @param
         */
        auto MousePositionEvent( const MousePosition& hover_event ) noexcept -> void;

        /**
         * @brief
         * @param
         */
        auto MouseButtonEvent( const MouseButton& click_event ) noexcept -> void;

        /**
         * @brief
         */
        auto QuitEvent() const noexcept -> void;

        /**
         * @brief
         */
        auto CalculateRenderTime() noexcept -> chrono::milliseconds;

      public:
        Editor() = delete;

        explicit Editor( const std::string& win_title );

        /**
         * @brief
         */
        ~Editor() noexcept = default;

        Editor( const Editor& other )                = delete;
        Editor& operator=( const Editor& other )     = delete;
        Editor( Editor&& other ) noexcept            = delete;
        Editor& operator=( Editor&& other ) noexcept = delete;

        auto ConfigureEditor() -> void;

        /**
         * @brief The main entry point for the editor.
         */
        auto Run() noexcept -> void;

        /**
         * @brief
         */
        auto WindowPtr() const noexcept CATCH_ATTR_LIFETIMEBOUND -> Window*;
    };

} // namespace LuxEditor

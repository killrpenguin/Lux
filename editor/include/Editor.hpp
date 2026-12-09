#pragma once

#include "EventManager.hpp"
#include "Renderer.hpp"
#include "Window.hpp"

#include <chrono>
#include <thread>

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

      private:
        std::unique_ptr< Window > window;
        std::unique_ptr< Renderer > renderer;

        std::jthread background_process;
        EventSystem event_system{};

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

        int color_range_min;
        int color_range_max;
        SelectionMode selection_mode{ SelectionMode::Normal };

        Palette palette_base{};
        Palette palette{};

        ImVec2 char_advance;
        Coordinates interactive_start;
        Coordinates interactive_end;
        bool check_comments{ true };
        float last_click{ -1.0F };

        /**
         * @brief
         * @param key
         * @param pressed
         */
        auto HandleKeyInput( const std::uint32_t key, const bool pressed ) noexcept -> void;

        /**
         * @brief
         * @param width
         * @param height
         */
        auto HandleResize( const Width width, const Height height ) const noexcept -> void;

        /**
         * @brief
         */
        auto CalculateRenderTime() noexcept -> chrono::milliseconds;

      public:
        Editor() = delete;

        Editor( const std::string& win_title );

        /**
         * @brief
         */
        ~Editor() noexcept;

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
        auto GLFWWindowPtr() const noexcept -> GLFWwindow*;

        /**
         * @brief
         */
        auto WindowPtr() const noexcept CATCH_ATTR_LIFETIMEBOUND -> Window*;
    };

} // namespace LuxEditor

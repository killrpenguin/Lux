#pragma once
#include "GLFW/glfw3.h"
#include "imgui.h"
#include "imgui_internal.h"

#include <array>
#include <optional>

#include "RenderComponents.hpp"
#include "Window.hpp"

namespace LuxEditor {
    enum class PaletteIndex : std::uint8_t {
        Default,
        Keyword,
        Number,
        String,
        CharLiteral,
        Punctuation,
        Preprocessor,
        Identifier,
        KnownIdentifier,
        PreprocIdentifier,
        Comment,
        MultiLineComment,
        Background,
        Cursor,
        Selection,
        ErrorMarker,
        Breakpoint,
        LineNumber,
        CurrentLineFill,
        CurrentLineFillInactive,
        CurrentLineEdge,
        Max,
    };

    struct Coordinates {
        int line{};
        int column{};

        Coordinates()  = default;
        ~Coordinates() = default;

        Coordinates( const int _line, const int _column )
            : line( _line ), column( _column ) {
        }

        static auto Invalid() -> Coordinates {
            return { -1, -1 };
        }

        auto operator==( const Coordinates& rhs ) const -> bool {
            return line == rhs.line && column == rhs.column;
        }

        auto operator!=( const Coordinates& rhs ) const -> bool {
            return line != rhs.line || column != rhs.column;
        }

        auto operator<( const Coordinates& rhs ) const -> bool {
            if ( line != rhs.line ) { return line < rhs.line; }
            return column < rhs.column;
        }

        auto operator>( const Coordinates& rhs ) const -> bool {
            if ( line != rhs.line ) { return line > rhs.line; }
            return column > rhs.column;
        }

        auto operator<=( const Coordinates& rhs ) const -> bool {
            if ( line != rhs.line ) { return line < rhs.line; }
            return column <= rhs.column;
        }

        auto operator>=( const Coordinates& rhs ) const -> bool {
            if ( line != rhs.line ) { return line > rhs.line; }
            return column >= rhs.column;
        }
    };

    struct Glyph {
        using char_type = char;
        char_type chr;
        PaletteIndex color_index = PaletteIndex::Default;

        bool Comment          : 1 { false };
        bool MultiLineComment : 1 { false };
        bool Preprocessor     : 1 { false };

        Glyph( const char_type val, const PaletteIndex index )
            : chr( val ), color_index( index ) {
        }
    };

    namespace chrono = std::chrono;
    using TimeDelta  = chrono::milliseconds;

    using namespace RenderComponents;

    class Renderer {
        constexpr static ImVec4 clear_color{ ImVec4( 0.45F, 0.55F, 0.60F, 1.00F ) };
        constexpr static std::size_t PanelCount{ 5 };
        constexpr static std::string RootDockspaceName{ "LuxEditor" };

        using Palette = std::array< ImU32, static_cast< unsigned >( PaletteIndex::Max ) >;
        using ImGuiDockspaceNodes = std::array< PanelVariant, PanelCount >;

        using Line  = std::vector< Glyph >;
        using Lines = std::vector< Line >;

        // Helper for combining multiple lambdas
        template < class... Ts > struct overloaded : Ts... {
            using Ts::operator()...;
        };

      private:
        ImGuiContext* context{ nullptr };

        float main_scale{};

        ImGuiID dockspace_id{};
        bool set_layout{ true };

        ImGuiDockspaceNodes DockedNodes;

        Palette palette_base{};
        Palette palette{};
        ImVec2 char_advance;
        float _line_spacing{ 1.0F };

        Lines lines{};

        auto RenderMenuBar() noexcept -> void;
        auto ConstructImGuiDockSpace() noexcept -> void;
        auto RenderRootDockspace() noexcept -> const ImGuiViewport*;

        auto static RenderAndSwapBuffers( GLFWwindow* window ) noexcept -> void;
        auto static LockImGuiDockNode( const ImGuiID node_id ) noexcept -> void;

        auto TextRender() -> void;

      public:
        Renderer() = delete;

        explicit Renderer( const std::string& glsl_ver );

        ~Renderer() noexcept;

        Renderer( const Renderer& other )                = default;
        Renderer& operator=( const Renderer& other )     = default;
        Renderer( Renderer&& other ) noexcept            = default;
        Renderer& operator=( Renderer&& other ) noexcept = default;

        /**
         * @brief Handle window resize.
         * @param width The new width of the window.
         * @param height The new height of the window.
         */
        static auto HandleResize( const Width& width, const Height& height ) noexcept -> void;

        /**
         * @brief Handle window resize.
         * @param tab_size The editor setting for a rendered tab width.
         * @param From The starting point of the line to measure.
         */
        auto TextDistanceToLineStart(
            const std::size_t line_size, const Coordinates& from, const float tab_size ) const
            -> float;

        /**
         * @brief Handle window resize.
         * @param width The new width of the window.
         * @param height The new height of the window.
         */
        auto Render( const TimeDelta time, const std::string_view renderable_text ) -> void;

        auto Render(
            const TimeDelta time, const std::string_view renderable_text,
            const Framebuffer& /*target_frame_buffer*/ ) -> void;

        /**
         * @brief Calculate the font scale.
         */
        static auto FontScale() noexcept -> float {
            const ImGuiStyle& style = ImGui::GetStyle();
            return style.FontSizeBase * style.FontScaleMain * style.FontScaleDpi;
        }

        /**
         * @brief Calculate the text size outside of an ImGui frame.
         * @param this_char Specify a specific character to measure.
         */
        static auto CalcTextSize( const char* this_char = "#" ) noexcept -> std::optional< float > {
            ImGuiIO& imgui_io = ImGui::GetIO();

            if ( imgui_io.Fonts->Fonts.empty() ) { return std::nullopt; }

            // NOLINTNEXTLINE
            ImFont* const font = imgui_io.Fonts->Fonts[0];
            ImGuiStyle& style  = ImGui::GetStyle();

            return font
                ->CalcTextSizeA(
                    style.FontSizeBase * style.FontScaleMain, FLT_MAX, -1.0F, this_char, nullptr,
                    nullptr )
                .x;
        }

        /**
         * @brief Calculate the distance from the current glyph's origin to the origin of the next
         * glyph.
         * @param spacing The default line spacing.
         */
        auto static CharacterAdvance( const float line_spacing = 1.0F ) noexcept
            -> std::optional< ImVec2 > {
            ImGuiIO& imgui_io = ImGui::GetIO();

            if ( imgui_io.Fonts->Fonts.empty() ) { return std::nullopt; }

            ImGuiStyle& style = ImGui::GetStyle();

            const float scaled_font_size =
                style.FontSizeBase * style.FontScaleMain * style.FontScaleDpi;

            const float line_height_with_spacing = scaled_font_size + style.ItemSpacing.y;

            if ( auto calc_text_size = CalcTextSize(); calc_text_size.has_value() ) {
                return std::make_optional< ImVec2 >(
                    *calc_text_size, line_height_with_spacing * line_spacing );
            }
            return std::nullopt;
        }
    };
} // namespace LuxEditor

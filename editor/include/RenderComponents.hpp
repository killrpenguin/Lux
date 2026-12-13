#pragma once

#include "Renderer.hpp"
#include "imgui.h"
#include "imgui_internal.h"

#include <array>
#include <source_location>
#include <string_view>
#include <typeindex>
#include <variant>

namespace RenderComponents {
    namespace render_components_detail {

#ifdef __GNUG__
#include <cxxabi.h>

        auto static constexpr demangle( const char* name ) -> std::string {
            int status = -4;
            std::unique_ptr< char, void ( * )( void* ) > res{
                abi::__cxa_demangle( name, nullptr, nullptr, &status ), std::free
            };
            return ( status == 0 ) ? res.get() : name;
        }
#else
        auto static demangle( const char* name ) -> std::string {
            return name;
        }
#endif

        template < typename T > consteval auto raw_fn_name() {
            return std::string_view{ std::source_location::current().function_name() };
        }

        template < typename T > consteval auto trim_name() -> std::string_view {
            constexpr auto sample     = raw_fn_name< void >();
            constexpr auto prefix_len = sample.find( "void" );
            constexpr auto suffix_len =
                sample.size() - ( prefix_len + 4 ); // 4 == sizeof("void") - 1

            constexpr auto full = raw_fn_name< T >();
            return full.substr( prefix_len, full.size() - prefix_len - suffix_len );
        }

        template < typename T > consteval auto trim_namespace() -> std::string_view {
            constexpr auto sample = trim_name< T >();

            constexpr auto full          = trim_name< T >();
            constexpr auto namespace_len = sample.rfind( "::" );
            if constexpr ( namespace_len == std::string_view::npos ) { return full; }

            return full.substr( namespace_len + 2, full.size() - namespace_len );
        }

        template < typename T >
        inline constexpr auto store_name = [] {
            constexpr auto panel_name = trim_namespace< T >();
            std::array< char, panel_name.size() + 1 > buf{};
            for ( std::size_t i = 0; i < panel_name.size(); ++i ) {
                buf.at( i ) = panel_name.at( i );
            }
            return std::move( buf ); // No RVO warning. It doesn't matter, this is comp time.
        }();

        template < typename T > consteval auto comp_type_name() -> std::string_view {
            return { store_name< T >.data(), store_name< T >.size() - 1 };
        }

    } // namespace render_components_detail

    namespace dtl = render_components_detail;

    template < typename TypeId > struct PanelBase {
      private:
        PanelBase() = default;

      public:
        static auto type() -> std::type_index {
            return typeid( TypeId );
        }

        consteval static auto panel_name() -> std::string_view {
            return dtl::comp_type_name< TypeId >();
        }
        friend TypeId;
    };

    struct Page {
        ImGuiID id{};
        std::string name{};

        Page() = default;

        explicit Page(
            const ImGuiID panel_id,
            const std::string_view panel_name = dtl::comp_type_name< Page >() )
            : id{ panel_id }, name{ panel_name } {
            ImGui::DockBuilderDockWindow( name.c_str(), panel_id );
        }

        template < typename... Args > auto Render( Args&&... args ) -> void {
            ImGui::Begin( name.c_str() );

            ImGui::PushStyleColor(
                // NOLINTNEXTLINE
                ImGuiCol_ChildBg, ImGui::ColorConvertU32ToFloat4( 0xff101010 ) );

            ImGui::PushStyleVar( ImGuiStyleVar_ItemSpacing, ImVec2( 0.0F, 0.0F ) );

            ImGui::BeginChild(
                "page", ImVec2(), 0,
                ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_AlwaysHorizontalScrollbar |
                    ImGuiWindowFlags_NoMove );

            ImGui::PushTabStop( true );

            // RENDER TEXT HERE.

            const std::string_view text{ args...[0] };
            ImGui::TextUnformatted( text.data(), text.data() + text.size() );

            // DONE RENDERING TEXT HERE.

            ImGui::PopTabStop();
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::PopStyleColor();
            ImGui::End();
        }
    };

    struct Stdout {
        ImGuiID id{};
        std::string name{};

        Stdout() = default;

        explicit Stdout(
            const ImGuiID panel_id,
            const std::string_view panel_name = dtl::comp_type_name< Stdout >() )
            : id{ panel_id }, name{ panel_name } {
            ImGui::DockBuilderDockWindow( name.c_str(), panel_id );
        }
        template < typename... Args > auto Render( Args&&... /*args*/ ) -> void {
            ImGui::Begin( name.c_str() );
            ImGui::End();
        }
    };

    struct Input {
        ImGuiID id{};
        std::string name{};

        Input() = default;
        explicit Input(
            const ImGuiID panel_id,
            const std::string_view panel_name = dtl::comp_type_name< Input >() )
            : id{ panel_id }, name{ panel_name } {
            ImGui::DockBuilderDockWindow( name.c_str(), panel_id );
        }
        template < typename... Args > auto Render( Args&&... /*args*/ ) -> void {
            ImGui::Begin( name.c_str() );
            ImGui::End();
        }
    };

    struct Stack {
        ImGuiID id{};
        std::string name{};

        Stack() = default;
        explicit Stack(
            const ImGuiID panel_id,
            const std::string_view panel_name = dtl::comp_type_name< Stack >() )
            : id{ panel_id }, name{ panel_name } {
            ImGui::DockBuilderDockWindow( name.c_str(), panel_id );
        }
        template < typename... Args > auto Render( Args&&... /*args*/ ) -> void {
            ImGui::Begin( name.c_str() );
            ImGui::End();
        }
    };

    struct Variables {
        ImGuiID id{};
        std::string name{};

        Variables() = default;
        explicit Variables(
            const ImGuiID panel_id,
            const std::string_view panel_name = dtl::comp_type_name< Variables >() )
            : id{ panel_id }, name{ panel_name } {
            ImGui::DockBuilderDockWindow( name.c_str(), panel_id );
        }

        template < typename... Args > auto Render( Args&&... /*args*/ ) -> void {
            ImGui::Begin( name.c_str() );
            ImGui::End();
        }
    };

    using PanelVariant = std::variant< std::monostate, Page, Stdout, Input, Stack, Variables >;

} // namespace RenderComponents

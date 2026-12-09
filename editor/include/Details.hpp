#pragma once

#include <cmath>
#include <concepts>
#include <limits>

namespace details {
    template < typename T >
    concept EpsilonRequirements = std::numeric_limits< T >::is_specialized and
                                  !std::numeric_limits< T >::is_integer and requires {
                                      {
                                          std::numeric_limits< T >::min()
                                      } -> std::convertible_to< T >;
                                      {
                                          std::numeric_limits< T >::epsilon()
                                      } -> std::convertible_to< T >;
                                  };

    struct notequal_fn {
        template <
            EpsilonRequirements T, auto RelativeEpsilon = std::numeric_limits< T >::epsilon(),
            auto AbsoluteEpsilon = std::numeric_limits< T >::min() >
        constexpr bool operator()( T lhs, T rhs ) const {
            const T diff{ std::abs( lhs - rhs ) };
            if ( diff <= AbsoluteEpsilon ) { return true; }

            return diff <= RelativeEpsilon * std::ranges::max( std::abs( lhs ), std::abs( rhs ) );
        }
    };

    inline constexpr notequal_fn nearly_equal;

    // Maybe use me ?
    struct CachedDockPanel {
        ImTextureID fbo_texture{ 0 };
        ImVec2 last_size{ 0.0, 0.0 };
        bool dirty{ true };

        auto Draw( const std::string& name ) noexcept -> void {
            ImGui::Begin( name.c_str() );
            const ImVec2 current_size{ ImGui::GetContentRegionAvail() };

            if ( nearly_equal( current_size.x, last_size.x ) or
                 nearly_equal( current_size.y, last_size.y ) ) {
                if ( current_size.x > 0 and current_size.y > 0 ) {
                    // ResizeFrameBuffer(current_size); Is this for the viewport?
                    last_size = current_size;
                    dirty     = true;
                }
            }

            if ( dirty and current_size.x > 0 and current_size.y > 0 ) {
                // BindFramebuffer();
                // PanelRender(); Render content in panel.
                // UnbindFramebuffer();
                dirty = false;
            }
            if ( current_size.x > 0 and current_size.y > 0 ) {
                ImGui::Image( fbo_texture, current_size );
            }
            ImGui::End();
        }
    };
}; // namespace details

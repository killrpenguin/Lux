#pragma once

#include "Window.hpp"
#include <variant>

namespace LuxEditor {

    namespace detail {
        template < class... Ts > std::variant< Ts... > to_variant( const std::variant< Ts... >& );

        template < class Alts, class Variant > inline constexpr bool is_alternative_v = false;

        template < class Alt, class... Ts >
        inline constexpr bool is_alternative_v< Alt, std::variant< Ts... > > =
            ( ... or std::is_same_v< Alt, Ts > );

    } // namespace detail
    struct WindowResize {
        template < detail_concepts::NonNarrowingToInt T >
        // NOLINTNEXTLINE
        explicit constexpr WindowResize( const T width_, const T height_ )
            : width{ width_ }, height{ height_ } {
        }
        Width width;
        Height height;
    };

    struct Keypress {
        template < detail_concepts::NonNarrowingToInt T >
        // NOLINTNEXTLINE
        explicit constexpr Keypress( const T key_, const T action_ )
            : key{ key_ }, action{ action_ } {
        }
        int key{};
        int action{};
    };

    struct MouseButton {
        template < detail_concepts::NonNarrowingToInt T >
        // NOLINTNEXTLINE
        explicit constexpr MouseButton( const T key_, const T action_ )
            : key{ key_ }, action{ action_ } {
        }
        int key{};
        int action{};
    };

    struct FramebufferResize {};
    struct MousePosition {};
    struct Quit {};
    struct Render {};
    struct Char {};

    template < class Alt, class Variant >
    concept IsEventType = requires( Variant var ) {
        requires detail::is_alternative_v< Alt, decltype( detail::to_variant( var ) ) >;
    };

    using EventVariant = std::variant<
        Keypress, MouseButton, MousePosition, WindowResize, FramebufferResize, Render, Quit, Char >;

} // namespace LuxEditor

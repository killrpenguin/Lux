#pragma once

#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <type_traits>
#include <typeindex>
#include <utility>
#include <variant>
#include <vector>

namespace LuxEditor {

    namespace detail {
        template < class... Ts > std::variant< Ts... > to_variant( const std::variant< Ts... >& );

        template < class Alts, class Variant > inline constexpr bool is_alternative_v = false;

        template < class Alt, class... Ts >
        inline constexpr bool is_alternative_v< Alt, std::variant< Ts... > > =
            ( ... or std::is_same_v< Alt, Ts > );

        template < typename TypeId > struct EventBase {
          private:
            EventBase() = default;

          public:
            static auto type() -> std::type_index {
                return typeid( TypeId );
            }
            friend TypeId;
        };

        struct Keypress : EventBase< Keypress > {};
        struct LeftMouse : EventBase< LeftMouse > {};
        struct RightMouse : EventBase< RightMouse > {};
        struct Render : EventBase< Render > {};

    } // namespace detail

    template < class TAlternative, class TVariant >
    concept IsEventType = requires( TVariant var ) {
        requires detail::is_alternative_v< TAlternative, decltype( detail::to_variant( var ) ) >;
    };

    template < class R, class T >
    concept CompatibleRange = std::ranges::input_range< R > &&
                              std::convertible_to< std::ranges::range_reference_t< R >, T >;

    class EventSystem {
      public:
        using FunctionType   = std::function< void( const void* ) >;
        using SubscriberType = std::pair< std::type_index, FunctionType >;

        using Subscribers = std::vector< SubscriberType >;

        using EventVariant = std::variant<
            std::monostate, detail::Keypress, detail::LeftMouse, detail::RightMouse,
            detail::Render >;

        using EventQueue = std::queue< EventVariant >;

        using value_type      = EventQueue::value_type;
        using size_type       = EventQueue::size_type;
        using reference       = EventQueue::reference;
        using const_reference = EventQueue::const_reference;

      private:
        EventQueue event_queue;
        Subscribers subscribers;

        mutable std::mutex mutex{};
        std::condition_variable condition_variable{};
        std::atomic< bool > exit_thread{ false };

        constexpr auto exit() const noexcept -> bool {
            return exit_thread;
        }

      public:
        EventSystem() = default;

        ~EventSystem() noexcept = default;

        EventSystem( const EventSystem& other )                = delete;
        EventSystem& operator=( const EventSystem& other )     = delete;
        EventSystem( EventSystem&& other ) noexcept            = delete;
        EventSystem& operator=( EventSystem&& other ) noexcept = delete;

        /**
         * @brief
         */
        auto wait() noexcept -> void {
            std::unique_lock< std::mutex > lock( mutex );
            condition_variable.wait(
                lock, [this] { return exit() || !empty(); } ); // sleep if false.
        }

        /**
         * @brief
         */
        auto empty() const noexcept -> bool {
            return event_queue.empty();
        }

        /**
         * @brief
         */
        template < CompatibleRange< value_type > R >
        auto push_range( R&& message_rng ) noexcept -> void {
            std::scoped_lock< std::mutex > lock( mutex );
            for ( auto&& message : std::forward< R >( message_rng ) ) {
                event_queue.emplace( std::forward< decltype( message ) >( message ) );
            }
            condition_variable.notify_one();
        }

        /**
         * @brief
         */
        auto push( const EventVariant& message ) noexcept -> void {
            std::scoped_lock< std::mutex > lock( mutex );
            event_queue.push( message );
            condition_variable.notify_one();
        }

        /**
         * @brief
         */
        template < typename T >
            requires IsEventType< T, EventVariant >
        auto pop( const T next_event ) noexcept -> EventVariant {
            std::unique_lock< std::mutex > lock( mutex );
            condition_variable.wait( lock, [this] { return !event_queue.empty(); } );
            auto message = event_queue.front();
            event_queue.pop();
            event_queue.emplace( EventVariant{ next_event } );
            return message;
        }

        /**
         * @brief
         */
        auto pop() noexcept -> value_type {
            std::unique_lock< std::mutex > lock( mutex );
            condition_variable.wait( lock, [this] { return !event_queue.empty(); } );
            auto message = event_queue.front();
            event_queue.pop();
            return message;
        }

        /**
         * @brief
         */
        auto ProcessEventsInBackground() noexcept -> void;

        auto quit() noexcept -> void {
            std::scoped_lock< std::mutex > lock( mutex );
            exit_thread = true;
            condition_variable.notify_one();
        }

        constexpr auto handle() noexcept CATCH_ATTR_LIFETIMEBOUND -> EventSystem* {
            return this;
        }

        template < typename EventType >
            requires IsEventType< EventType, EventVariant >
        auto subscribe( const FunctionType& handler ) noexcept -> void {
            subscribers.emplace_back( EventType::type(), [handler]( const void* event_ptr ) {
                handler( *static_cast< const EventType* >( event_ptr ) );
            } );
        }
    };

} // namespace LuxEditor

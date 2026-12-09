#include "EventManager.hpp"

namespace LuxEditor {
    auto EventSystem::ProcessEventsInBackground() noexcept -> void {
        while ( !exit_thread ) {
            wait();
            if ( !empty() ) {
                for ( auto& subscriber : subscribers ) {
                    if ( subscriber.first == detail::Keypress::type() ) {
                        fmt::println( std::cerr, "Very loud hello!" );
                    }
                }
            }
            if ( exit() && empty() ) { break; }
        }
        fmt::println( std::cerr, "Exiting event thread." );
    }

} // namespace LuxEditor

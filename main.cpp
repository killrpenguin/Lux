#include "Debug.hpp"
#include "Editor.hpp"
#include "VirtualMachine.hpp"

#include <cstdlib>
#include <iostream>


#include "argh.h"

namespace LL = LuxLibrary;
using LLD    = LL::Debug;

// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers,
// cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
#pragma clang unsafe_buffer_usage begin
auto main( int argc, const char* argv[] ) -> int {
    try {
        LL::VirtualMachine virtual_machine{};

        argh::parser cmdl(
            {
                "-r",
                "--run",

                "-e",
                "--editor",

                "-t",
                "--tui",
            } );

        cmdl.parse( argc, argv );

        if ( cmdl( { "-r", "--run" } ) ) {
            virtual_machine.RunFile( cmdl( "-r", "run" ).str() );
        } else if ( cmdl[{ "-e", "--editor" }] ) {
            LuxEditor::Editor editor{ "Lux Editor" };

            editor.Run();

        } else if ( cmdl[{ "-t", "--tui" }] ) {
            virtual_machine.RunRepl();
        }

    } catch ( const std::exception& err ) {
        std::cerr << "Caught an unknown exception. \n\t" << err.what();
        return EXIT_FAILURE;
    }
}
#pragma clang unsafe_buffer_usage end
// NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers,
// cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

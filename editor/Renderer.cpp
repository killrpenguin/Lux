#include "Renderer.hpp"
#include "RenderComponents.hpp"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "imgui_internal.h"

#include <variant>

namespace LuxEditor {
    Renderer::Renderer( const std::string& glsl_ver )
        : context{
              [] {
                  IMGUI_CHECKVERSION();
                  return ImGui::CreateContext();
              }(),
          } {
        GLFWwindow* window{ glfwGetCurrentContext() };

        if ( window == nullptr ) { throw std::runtime_error( "GLFW context is a nullptr" ); }

        if ( context == nullptr ) { throw std::runtime_error( "Failed to initialize ImGui" ); }

        ImGuiIO& imgui_io = ImGui::GetIO();

        (void)imgui_io;
        imgui_io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
        imgui_io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;     // Enable Docking

        ImGuiStyle& style = ImGui::GetStyle();

        ImGui::StyleColorsDark();

        if ( ( imgui_io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable ) != 0 ) {
            style.WindowRounding              = 0.0F;
            style.Colors[ImGuiCol_WindowBg].w = 1.0F;
        }

        constexpr float FSB{ 13.0F };
        constexpr float RNDING{ 3.0F };

        style.FontSizeBase  = FSB; // originally set to 16.0F
        style.FrameRounding = RNDING;
        style.GrabRounding  = RNDING;

        main_scale = ImGui_ImplGlfw_GetContentScaleForMonitor( glfwGetPrimaryMonitor() );

        // Setup scaling
        style.ScaleAllSizes( main_scale );
        style.FontScaleDpi           = main_scale;
        imgui_io.ConfigDpiScaleFonts = true;

        imgui_io.ConfigDpiScaleViewports  = true;
        style.WindowRounding              = 0.0F;
        style.Colors[ImGuiCol_WindowBg].w = 1.0F;

        // Setup Platform/Renderer backends
        ImGui_ImplGlfw_InitForOpenGL( window, true );
        ImGui_ImplOpenGL3_Init( glsl_ver.c_str() );
    }

    Renderer::~Renderer() noexcept {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }

    auto Renderer::HandleResize( const Width& width, const Height& height ) noexcept -> void {
        ImGuiIO& imgui_io = ImGui::GetIO();
        imgui_io.DisplaySize =
            ImVec2( static_cast< float >( width() ), static_cast< float >( height() ) );
    }

    auto Renderer::RenderMenuBar() noexcept -> void {
        if ( ImGui::BeginMenuBar() ) {
            if ( ImGui::BeginMenu( "File" ) ) {
                if ( ImGui::MenuItem( "Quit", "Alt-F4" ) ) {
                    GLFWwindow* window{ glfwGetCurrentContext() };
                    glfwSetWindowShouldClose( window, GLFW_TRUE );
                }
                ImGui::EndMenu();
            }

            if ( ImGui::BeginMenu( "Window" ) ) {
                if ( ImGui::MenuItem( "Reset Default Layout" ) ) { set_layout = true; }
                ImGui::EndMenu();
            }

            ImGui::EndMenuBar();
        }
    }

    auto Renderer::LockImGuiDockNode( const ImGuiID node_id ) noexcept -> void {
        if ( ImGuiDockNode* top_node = ImGui::DockBuilderGetNode( node_id ) ) {
            top_node->LocalFlags |= ImGuiDockNodeFlags_NoTabBar; // Hide tab & window menu
            top_node->LocalFlags |=
                ImGuiDockNodeFlags_NoDockingSplit;               // Prevent splitting this node
            top_node->LocalFlags |=
                ImGuiDockNodeFlags_NoDockingOverMe;              // Prevent dropping other tabs here
            top_node->LocalFlags |= ImGuiDockNodeFlags_NoResize; // Lock splitter bar
            top_node->LocalFlags |= ImGuiDockNodeFlags_NoUndocking; // Prevent dragging out
        }
    }

    auto Renderer::ConstructImGuiDockSpace() noexcept -> void {
        dockspace_id = ImGui::GetID( RootDockspaceName.c_str() );
        ImGui::DockSpaceOverViewport( dockspace_id, ImGui::GetMainViewport() );

        ImGui::DockBuilderRemoveNode( dockspace_id );
        ImGui::DockBuilderAddNode( dockspace_id, ImGuiDockNodeFlags_DockSpace );

        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::DockBuilderSetNodeSize( dockspace_id, viewport->WorkSize );

        ImGuiID dock_main = dockspace_id; // Do I need this?

        constexpr float RightPanelRatio{ 0.25F };
        ImGuiID right_side_panel = ImGui::DockBuilderSplitNode(
            dock_main, ImGuiDir_Right, RightPanelRatio, nullptr, &dock_main );

        constexpr float BottomPanelRatio{ 0.30F };
        ImGuiID console_panel = ImGui::DockBuilderSplitNode(
            dock_main, ImGuiDir_Down, BottomPanelRatio, nullptr, &dock_main );

        LockImGuiDockNode( dock_main );

        DockedNodes = {
            Stdout{ console_panel },       Input{ console_panel }, Stack{ right_side_panel },
            Variables{ right_side_panel }, Page{ dock_main },
        };

        ImGui::DockBuilderFinish( dockspace_id );
    }

    auto Renderer::RenderRootDockspace() noexcept -> const ImGuiViewport* {
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos( viewport->WorkPos );
        ImGui::SetNextWindowSize( viewport->WorkSize );
        ImGui::SetNextWindowViewport( viewport->ID );

        constexpr ImGuiWindowFlags host_flags =
            ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

        ImGui::PushStyleVar( ImGuiStyleVar_WindowRounding, 0.0F );
        ImGui::PushStyleVar( ImGuiStyleVar_WindowBorderSize, 0.0F );
        ImGui::PushStyleVar( ImGuiStyleVar_WindowPadding, ImVec2( 0.0F, 0.0F ) );

        ImGui::Begin( "RootDockspaceWindow", nullptr, host_flags );
        ImGui::PopStyleVar( 3 );

        RenderMenuBar();

        dockspace_id = ImGui::GetID( RootDockspaceName.c_str() );

        if ( ImGui::DockBuilderGetNode( dockspace_id ) == nullptr || set_layout ) {
            set_layout = false;
            ConstructImGuiDockSpace();
        }

        ImGui::DockSpace( dockspace_id, ImVec2( 0.0F, 0.0F ), ImGuiDockNodeFlags_None );
        ImGui::End();

        return viewport;
    }

    auto Renderer::RenderAndSwapBuffers( GLFWwindow* window ) noexcept -> void {
        ImGui::Render();

        int display_w{};
        int display_h{};

        glfwGetFramebufferSize( window, &display_w, &display_h );
        glViewport( 0, 0, display_w, display_h );

        glClearColor(
            clear_color.x * clear_color.w, clear_color.y * clear_color.w,
            clear_color.z * clear_color.w, clear_color.w );

        glClear( GL_COLOR_BUFFER_BIT );

        ImGui_ImplOpenGL3_RenderDrawData( ImGui::GetDrawData() );

        ImGuiIO& imgui_io = ImGui::GetIO();

        if ( ( imgui_io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable ) != 0 ) {
            GLFWwindow* backup_current_context = glfwGetCurrentContext();
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
            glfwMakeContextCurrent( backup_current_context );
        }

        glfwSwapBuffers( window );
    }

    auto Renderer::Render(
        const TimeDelta /*time*/, const std::string_view renderable_text,
        const Framebuffer& /*target_frame_buffer*/ ) -> void {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();

        ImGui::NewFrame();

        const ImGuiViewport* viewport{ RenderRootDockspace() };

        if ( viewport == nullptr ) { throw std::runtime_error( "ImGui viewport  is nullptr" ); }

        for ( auto& panel_node : DockedNodes ) {
            std::visit(
                [&]( auto&& arg ) {
                    using T = std::decay_t< decltype( arg ) >;
                    if constexpr ( std::is_same_v< std::monostate, T > ) {
                        return;
                    } else if constexpr ( std::is_same_v< Page, T > ) {
                        arg.Render( renderable_text );
                    } else {
                        arg.Render();
                    }
                },
                panel_node );
        }
        GLFWwindow* window{ glfwGetCurrentContext() };

        if ( window == nullptr ) { throw std::runtime_error( "GLFW context is a nullptr" ); }

        RenderAndSwapBuffers( window );
    }

    auto Renderer::Render( const TimeDelta /*time*/, const std::string_view renderable_text )
        -> void {
        GLFWwindow* window{ glfwGetCurrentContext() };

        if ( window == nullptr ) { throw std::runtime_error( "GLFW context is a nullptr" ); }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();

        ImGui::NewFrame();

        const ImGuiViewport* viewport{ RenderRootDockspace() };

        if ( viewport == nullptr ) { throw std::runtime_error( "ImGui viewport  is nullptr" ); }

        for ( auto& panel_node : DockedNodes ) {
            std::visit(
                [&]( auto&& arg ) {
                    using T = std::decay_t< decltype( arg ) >;
                    if constexpr ( std::is_same_v< std::monostate, T > ) {
                        return;
                    } else if constexpr ( std::is_same_v< Page, T > ) {
                        arg.Render( renderable_text );
                    } else {
                        arg.Render();
                    }
                },
                panel_node );
        }

        RenderAndSwapBuffers( window );
    }

    // auto Renderer::TextDistanceToLineStart(
    //     const std::size_t line_len, const Coordinates& from, const float tab_size ) const ->
    //     float { const auto& line = lines.at( static_cast< std::size_t >( from.line ) );
    //
    //     const float space_size{ FontSize( " " ) };
    //
    //     float distance{ 0.0F };
    //
    //     std::size_t itr{ 0U };
    //
    //     while ( itr < line_len and itr < static_cast< unsigned >( from.column ) ) {
    //         if ( line.at( itr ).chr == '\t' ) {
    //             // static cast to int rather than use std::floor. since all floats are >  0.
    //             // The C++ standard gaurantees casting to int rounds down.
    //             const int floor =
    //                 static_cast< int >( ( 1.0F + distance ) / ( tab_size * space_size ) );
    //
    //             distance = ( 1.0F + static_cast< float >( floor ) ) * ( tab_size * space_size );
    //             ++itr;
    //         } else {
    //             const std::array< Glyph::char_type, 2 > tmp{ line.at( itr ).chr, '\0' };
    //             distance += FontSize( tmp.data() );
    //         }
    //     }
    //
    //     return distance;
    // }
    //
    // auto Renderer::TextRender() -> void {
    //     /* Compute mCharAdvance regarding to scaled font size (Ctrl + mouse wheel)*/
    //     const float fontSize =
    //         ImGui::GetFont()
    //             ->CalcTextSizeA( ImGui::GetFontSize(), FLT_MAX, -1.0F, "#", nullptr, nullptr )
    //             .x;
    //     char_advance = ImVec2( fontSize, ImGui::GetTextLineHeightWithSpacing() * line_spacing );
    //
    //     //        Update palette with the current alpha from style
    //     for ( int i = 0; i < static_cast< int >( PaletteIndex::Max ); ++i ) {
    //         auto color  = ImGui::ColorConvertU32ToFloat4( palette_base[i] );
    //         color.w    *= ImGui::GetStyle().Alpha;
    //         palette[i]  = ImGui::ColorConvertFloat4ToU32( color );
    //     }
    //
    //     static std::string buffer;
    //     constexpr int left_margin{ 10 };
    //     float text_start{ 20.0F };
    //
    //     ImVec2 contentSize = ImGui::GetWindowContentRegionMax();
    //     ImDrawList* drawList{ ImGui::GetWindowDrawList() };
    //
    //     float longest( text_start );
    //
    //     // if ( scroll_to_top ) {
    //     //     scroll_to_top = false;
    //     //     ImGui::SetScrollY( 0.F );
    //     // }
    //
    //     ImVec2 cursorScreenPos = ImGui::GetCursorScreenPos();
    //     auto scrollX           = ImGui::GetScrollX();
    //     auto scrollY           = ImGui::GetScrollY();
    //
    //     auto lineNo       = static_cast< std::size_t >( std::floor( scrollY / char_advance.y ) );
    //     int globalLineMax = static_cast< int >( lines.size() );
    //
    //     const std::size_t lineMax = std::max(
    //         static_cast< std::size_t >( 0 ),
    //         std::min(
    //             lines.size() - 1, lineNo + static_cast< std::size_t >( std::floor(
    //                                            ( scrollY + contentSize.y ) / char_advance.y ) ) )
    //                                            );
    //
    //     // Deduce mTextStart by evaluating mLines size (global lineMax) plus two spaces as
    //     // text width
    //     std::array< char, 16 > buf{};
    //
    //     if ( const int err = snprintf( buf.data(), 16, " %d ", globalLineMax ); err < 0 ) {
    //         assert( false && "Encoding error in sprintf function." );
    //     }
    //
    //     text_start = ImGui::GetFont()
    //                      ->CalcTextSizeA(
    //                          ImGui::GetFontSize(), FLT_MAX, -1.0F, buf.data(), nullptr, nullptr )
    //                      .x +
    //                  left_margin;
    //
    //     if ( !lines.empty() ) {
    //         const float fontScale = ImGui::GetFontSize() / ImGui::GetStyle().FontSizeBase;
    //
    //         float spaceSize =
    //             ImGui::GetFont()
    //                 ->CalcTextSizeA( ImGui::GetFontSize(), FLT_MAX, -1.0F, " ", nullptr, nullptr
    //                 ) .x;
    //
    //         while ( lineNo <= lineMax ) {
    //             ImVec2 lineStartScreenPos =
    //                 ImVec2( cursorScreenPos.x, cursorScreenPos.y + char_advance.y * lineNo );
    //             ImVec2 textScreenPos =
    //                 ImVec2( lineStartScreenPos.x + text_start, lineStartScreenPos.y );
    //
    //             auto& line = lines.at( lineNo );
    //
    //             longest = std::max(
    //                 text_start + TextDistanceToLineStart(
    //                                  Coordinates( lineNo, static_cast< int >( line.size() ) ) ),
    //                 longest );
    //
    //             // auto columnNo = 0;
    //             Coordinates lineStartCoord( lineNo, 0 );
    //             Coordinates lineEndCoord( lineNo, static_cast< int >( line.size() ) );
    //
    //             // Draw line number (right aligned)
    //             if ( const int err = snprintf( buf.data(), 16, "%d  ", lineNo + 1 ); err < 0 ) {
    //                 assert( false && "Encoding error in sprintf function." );
    //             };
    //
    //             auto lineNoWidth =
    //                 ImGui::GetFont()
    //                     ->CalcTextSizeA(
    //                         ImGui::GetFontSize(), FLT_MAX, -1.0F, buf.data(), nullptr, nullptr )
    //                     .x;
    //
    //             drawList->AddText(
    //                 ImVec2( lineStartScreenPos.x + text_start - lineNoWidth, lineStartScreenPos.y
    //                 ), palette[static_cast< int >( PaletteIndex::LineNumber )], buf.data() );
    //
    //             ++lineNo;
    //         }
    //     }
    //
    //     ImGui::Dummy(
    //         ImVec2( ( longest + 2 ), static_cast< float >( lines.size() ) * char_advance.y ) );
    // }

} // namespace LuxEditor

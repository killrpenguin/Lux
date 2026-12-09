set(INCLUDE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/include/")

set(HEADER_LIST
	"${INCLUDE_PATH}Details.hpp"
	"${INCLUDE_PATH}Editor.hpp"
	"${INCLUDE_PATH}EventManager.hpp"
	"${INCLUDE_PATH}Renderer.hpp"
	"${INCLUDE_PATH}RenderComponents.hpp"
	"${INCLUDE_PATH}Window.hpp"
)

set(SRC_LIST
	"Details.cpp"
    	"Editor.cpp"
	"EventManager.cpp"
    	"Renderer.cpp"
    	"Window.cpp"
)

add_library(editor ${SRC_LIST} ${HEADER_LIST})

target_precompile_headers(editor PUBLIC "${CMAKE_SOURCE_DIR}/lib/include/pch.hpp")

set_target_properties(editor PROPERTIES UNITY_BUILD ON)

target_compile_options(editor PUBLIC
    $<$<CONFIG:Debug>:-g -O3>
    $<$<CONFIG:Release>:-O3 -DNDEBUG>
    $<$<CXX_COMPILER_ID:Clang>: ${COMPILER_FLAGS} -std=c++2c>
)

target_include_directories(editor PUBLIC ${INCLUDE_PATH})

target_link_libraries(editor PUBLIC LL fmt::fmt imgui glfw glad )

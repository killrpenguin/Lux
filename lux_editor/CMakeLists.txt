set(INCLUDE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/include/")

set(HEADER_LIST
	"${INCLUDE_PATH}Editor.hpp"
)

set(SRC_LIST
    	"Editor.cpp"
)

add_library(gui ${SRC_LIST} ${HEADER_LIST})

target_precompile_headers(gui PUBLIC "${CMAKE_SOURCE_DIR}/lib/include/pch.hpp")

set_target_properties(gui PROPERTIES UNITY_BUILD ON)

target_compile_options(gui PUBLIC
    $<$<CONFIG:Debug>:-g -O3>
    $<$<CONFIG:Release>:-O3 -DNDEBUG>
    $<$<CXX_COMPILER_ID:Clang>: ${COMPILER_FLAGS} -std=c++2c>
)

target_include_directories(gui PUBLIC ${INCLUDE_PATH})

target_link_libraries(gui PUBLIC LL fmt::fmt imgui glfw glad )

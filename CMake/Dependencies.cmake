include(FetchContent)

set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

FetchContent_Declare(
        argh
	GIT_REPOSITORY https://github.com/adishavit/argh.git
        GIT_TAG master
        EXCLUDE_FROM_ALL
        SYSTEM
        SOURCE_DIR "${CMAKE_SOURCE_DIR}/vendor/argh"
)

FetchContent_MakeAvailable(argh)

FetchContent_Declare(
        fmt
        GIT_REPOSITORY https://github.com/fmtlib/fmt.git
        GIT_TAG main
        EXCLUDE_FROM_ALL
        SYSTEM
        SOURCE_DIR "${CMAKE_SOURCE_DIR}/vendor/fmt"
)

FetchContent_MakeAvailable(fmt)

FetchContent_Declare(
	glfw3
	GIT_REPOSITORY https://github.com/glfw/glfw.git
	GIT_TAG master
	EXCLUDE_FROM_ALL
	SYSTEM
	SOURCE_DIR "${CMAKE_SOURCE_DIR}/vendor/glfw"
)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glfw3)

add_subdirectory("${CMAKE_SOURCE_DIR}/vendor/glad" EXCLUDE_FROM_ALL SYSTEM)

add_subdirectory("${CMAKE_SOURCE_DIR}/vendor/imgui" EXCLUDE_FROM_ALL SYSTEM)

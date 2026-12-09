find_package(Catch2 3 REQUIRED)

# Compile test_main.cpp once
add_library(test_main OBJECT TestsMain.cpp)
target_link_libraries(test_main PRIVATE Catch2::Catch2)

add_executable(UnitTests $<TARGET_OBJECTS:test_main>
	"CompilerTests.cpp"
	"ReplTests.cpp"
	"InputTests.cpp"
	"ValueTests.cpp"
	"ScannerTests.cpp"
	"RegisterVMTests.cpp")

target_link_libraries(UnitTests PRIVATE LL Catch2::Catch2)

add_executable(RenderTests $<TARGET_OBJECTS:test_main>
	"RenderTests.cpp"
)

target_link_libraries(RenderTests PRIVATE editor imgui Catch2::Catch2)






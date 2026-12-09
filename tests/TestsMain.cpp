// test_main.cpp
#include <catch2/catch_session.hpp> // Catch2 v3 (use <catch2/catch.hpp> for v2)

int main(int argc, char* argv[]) {
    // Optional custom setup here
    return Catch::Session().run(argc, argv);
}

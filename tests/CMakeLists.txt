include(FetchContent)

# ------------------------------------------------------------
# GoogleTest configuration
# ------------------------------------------------------------

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.17.0
        GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(googletest)

# ------------------------------------------------------------
# Unit test sources
# ------------------------------------------------------------

file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/*_test.cpp"
)

add_executable(renderer_tests ${TEST_SOURCES})

target_link_libraries(renderer_tests PRIVATE
        renderer_core
        GTest::gtest_main
)

target_compile_features(renderer_tests PRIVATE
        cxx_std_20
)

# ------------------------------------------------------------
# Test discovery
# ------------------------------------------------------------

include(GoogleTest)

gtest_discover_tests(renderer_tests)
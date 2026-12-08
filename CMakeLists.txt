cmake_minimum_required(VERSION 3.20)

project(renderer VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

# ------------------------------------------------------------
# Dependencies
# ------------------------------------------------------------

find_package(OpenGL REQUIRED)

add_subdirectory(deps)

# ------------------------------------------------------------
# Core library
# ------------------------------------------------------------

file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/graphics/allocators/*.cpp"
)

add_library(renderer_core STATIC ${CORE_SOURCES})

target_include_directories(renderer_core PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_compile_features(renderer_core PUBLIC
        cxx_std_20
)

# ------------------------------------------------------------
# Application
# ------------------------------------------------------------

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

list(REMOVE_ITEM SOURCES ${CORE_SOURCES})


add_executable(renderer ${SOURCES})

target_include_directories(renderer PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/deps"
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(renderer PRIVATE
        renderer_core
        OpenGL::GL
        glad
        glfw
        glm
        imgui
        metis
        nlohmann_json
        tinyobjloader
)

# ------------------------------------------------------------
# Resources
# ------------------------------------------------------------

add_custom_target(copy_resources ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/resources"
        "$<TARGET_FILE_DIR:renderer>/resources"
        VERBATIM
)

add_dependencies(renderer copy_resources)

# ------------------------------------------------------------
# Unit tests
# ------------------------------------------------------------

if (BUILD_TESTING)
    add_subdirectory(tests)
endif ()
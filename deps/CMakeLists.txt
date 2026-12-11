# ===========================================================================
# Third-party dependencies
# ===========================================================================

find_package(OpenGL REQUIRED)

# ---------------------------------------------------------------------------
# GLAD
# ---------------------------------------------------------------------------

add_library(glad STATIC
        glad/glad.cpp
)

target_include_directories(glad PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}"
)

# ---------------------------------------------------------------------------
# ImGui File Browser
# ---------------------------------------------------------------------------

add_library(imgui_filebrowser INTERFACE)

target_include_directories(imgui_filebrowser INTERFACE
        "${CMAKE_CURRENT_SOURCE_DIR}/imgui_filebrowser"
)

target_link_libraries(imgui_filebrowser INTERFACE imgui)

# ---------------------------------------------------------------------------
# GLFW
# ---------------------------------------------------------------------------

add_library(glfw STATIC IMPORTED GLOBAL)

set_target_properties(glfw PROPERTIES
        IMPORTED_LOCATION
        "${CMAKE_CURRENT_SOURCE_DIR}/glfw/glfw3.lib"

        INTERFACE_INCLUDE_DIRECTORIES
        "${CMAKE_CURRENT_SOURCE_DIR}/glfw"
)

# ---------------------------------------------------------------------------
# GLM
# ---------------------------------------------------------------------------

add_library(glm INTERFACE)

target_include_directories(glm INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

# ---------------------------------------------------------------------------
# ImGui
# ---------------------------------------------------------------------------

add_library(imgui STATIC
        imgui/imgui/imgui.cpp
        imgui/imgui/imgui_draw.cpp
        imgui/imgui/imgui_tables.cpp
        imgui/imgui/imgui_widgets.cpp
        imgui/imgui/imgui_demo.cpp
        imgui/imgui/imgui_impl_glfw.cpp
        imgui/imgui/imgui_impl_opengl3.cpp
)

target_include_directories(imgui PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/imgui
        ${CMAKE_CURRENT_SOURCE_DIR}/imgui/backends
)

target_link_libraries(imgui PUBLIC
        glfw
        OpenGL::GL
)

# ---------------------------------------------------------------------------
# METIS
# ---------------------------------------------------------------------------

add_library(metis STATIC IMPORTED GLOBAL)

set_target_properties(metis PROPERTIES
        IMPORTED_LOCATION
        "${CMAKE_CURRENT_SOURCE_DIR}/Metis-5.1.0/Libs/metis_idx32.lib"

        INTERFACE_INCLUDE_DIRECTORIES
        "${CMAKE_CURRENT_SOURCE_DIR}/Metis-5.1.0/Include"
)

# ---------------------------------------------------------------------------
# Nlohmann JSON
# ---------------------------------------------------------------------------

add_library(nlohmann_json INTERFACE)

target_include_directories(nlohmann_json INTERFACE
        "${CMAKE_CURRENT_SOURCE_DIR}/nlohmann/include"
)

# ---------------------------------------------------------------------------
# TinyObjLoader
# ---------------------------------------------------------------------------

add_library(tinyobjloader INTERFACE)

target_include_directories(tinyobjloader INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/tiny_obj
)
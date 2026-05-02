cmake_minimum_required(VERSION 3.16)
project(SolarSystem VERSION 1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)

# GLM - use system package or header-only
find_package(glm QUIET)
if(NOT glm_FOUND)
    # GLM is header-only, just add include path if installed
    if(EXISTS "/usr/include/glm")
        include_directories("/usr/include")
    endif()
endif()

# Third party directory
set(THIRD_PARTY_DIR "${CMAKE_SOURCE_DIR}/third_party")

# Dear ImGui - download sources
set(IMGUI_DIR "${THIRD_PARTY_DIR}/imgui")
if(NOT EXISTS "${IMGUI_DIR}/imgui.cpp")
    file(MAKE_DIRECTORY "${IMGUI_DIR}")
    file(MAKE_DIRECTORY "${IMGUI_DIR}/backends")
    
    message(STATUS "Downloading ImGui sources...")
    file(DOWNLOAD "https://raw.githubusercontent.com/ocornut/imgui/v1.90.1/imgui.cpp" "${IMGUI_DIR}/imgui.cpp")
    file(DOWNLOAD "https://raw.githubusercontent.com/ocornut/imgui/v1.90.1/imgui.h" "${IMGUI_DIR}/imgui.h")
    file(DOWNLOAD "https://raw.githubusercontent.com/ocornut/imgui/v1.90.1/imgui_demo.cpp" "${IMGUI_DIR}/imgui_demo.cpp")
    file(DOWNLOAD "https://raw.githubusercontent.com/ocornut/imgui/v1.90.1/imgui_draw.cpp" "${IMGUI_DIR}/imgui_draw.cpp")
    file(DOWNLOAD "https://raw.githubusercontent.com/ocornut/imgui/v1.90.1/imgui_tables.cpp" "${IMGUI_DIR}/imgui_tables.cpp")
    file(DOWNLOAD "https://raw.githubusercontent.com/ocornut/imgui/v1.90.1/imgui_widgets.cpp" "${IMGUI_DIR}/imgui_widgets.cpp")
    file(DOWNLOAD "https://raw.githubusercontent.com/ocornut/imgui/v1.90.1/backends/imgui_impl_glfw.cpp" "${IMGUI_DIR}/backends/imgui_impl_glfw.cpp")
    file(DOWNLOAD "https://raw.githubusercontent.com/ocornut/imgui/v1.90.1/backends/imgui_impl_glfw.h" "${IMGUI_DIR}/backends/imgui_impl_glfw.h")
    file(DOWNLOAD "https://raw.githubusercontent.com/ocornut/imgui/v1.90.1/backends/imgui_impl_opengl3.cpp" "${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp")
    file(DOWNLOAD "https://raw.githubusercontent.com/ocornut/imgui/v1.90.1/backends/imgui_impl_opengl3.h" "${IMGUI_DIR}/backends/imgui_impl_opengl3.h")
endif()

set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

# GLAD - download pre-generated OpenGL loader
set(GLAD_DIR "${THIRD_PARTY_DIR}/glad")
if(NOT EXISTS "${GLAD_DIR}/include/glad/gl.h")
    file(MAKE_DIRECTORY "${GLAD_DIR}/include/glad")
    file(MAKE_DIRECTORY "${GLAD_DIR}/src")
    
    message(STATUS "Downloading GLAD sources...")
    file(DOWNLOAD "https://raw.githubusercontent.com/glad-gl/glad/master/glad/include/glad/gl.h" "${GLAD_DIR}/include/glad/gl.h")
    file(DOWNLOAD "https://raw.githubusercontent.com/glad-gl/glad/master/glad/src/gl.c" "${GLAD_DIR}/src/gl.c")
endif()

# Create main executable
add_executable(solar_system
    src/main.cpp
    src/solar_system.cpp
    src/renderer.cpp
    ${IMGUI_SOURCES}
    ${GLAD_DIR}/src/gl.c
)

target_include_directories(solar_system PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${IMGUI_DIR}
    ${GLAD_DIR}/include
)

target_link_libraries(solar_system PRIVATE
    OpenGL::GL
    glfw
)

# Link GLM if found as package, otherwise it's header-only
if(glm_FOUND)
    target_link_libraries(solar_system PRIVATE glm::glm)
endif()

# Platform-specific settings
if(WIN32)
    target_compile_definitions(solar_system PRIVATE _CRT_SECURE_NO_WARNINGS)
    if(MSVC)
        target_compile_options(solar_system PRIVATE /W4)
    else()
        target_compile_options(solar_system PRIVATE -Wall -Wextra)
    endif()
else()
    target_compile_options(solar_system PRIVATE -Wall -Wextra)
    target_link_libraries(solar_system PRIVATE m)
endif()

# Install
install(TARGETS solar_system DESTINATION bin)

cmake_minimum_required(VERSION 3.14)
project(WebGPUDawnTriangle CXX)

set(CMAKE_CXX_STANDARD 17)

if (EMSCRIPTEN)
    # Web / Emscripten Build
    set(WEBGPU_BACKEND "EMSCRIPTEN")
    
    # Still need the distribution for the C++ wrapper/headers, but not the backend lib
    # The distro CMake should handle EMSCRIPTEN backend by not linking Dawn
    FetchContent_Declare(
        webgpu
        GIT_REPOSITORY https://github.com/eliemichel/WebGPU-distribution
        GIT_TAG        dawn-7069
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(webgpu)
    
    # Emscripten creates "libglfw3.a" internally, glfw3webgpu helps with surface
    FetchContent_Declare(
        glfw3webgpu
        GIT_REPOSITORY https://github.com/eliemichel/glfw3webgpu
        GIT_TAG        main
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(glfw3webgpu)

    add_executable(triangle_web main_web.cpp)
    
    # Link Settings
    target_link_libraries(triangle_web PRIVATE webgpu glfw3webgpu)
    
    # Emscripten flags
    target_link_options(triangle_web PRIVATE 
        "-sUSE_GLFW=3" 
        "-sUSE_WEBGPU=1"
        "-sWASM=1"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sNO_EXIT_RUNTIME=0"
    )
    
else()
    # Native Build
    # Dependency: WebGPU (Dawn)
    include(FetchContent)
    FetchContent_Declare(
        webgpu
        GIT_REPOSITORY https://github.com/eliemichel/WebGPU-distribution
        GIT_TAG        dawn-7069
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(webgpu)

    # Dependency: GLFW
    FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw
        GIT_TAG        3.4
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(glfw)

    # Dependency: glfw3webgpu (Helper for surface creation)
    FetchContent_Declare(
        glfw3webgpu
        GIT_REPOSITORY https://github.com/eliemichel/glfw3webgpu
        GIT_TAG        main
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(glfw3webgpu)

    # Main executable
    add_executable(triangle main.cpp)

    # Link dependencies
    target_link_libraries(triangle PRIVATE webgpu glfw glfw3webgpu)
endif()

# Copy assets if strictly needed (none for a generated triangle)

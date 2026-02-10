# WebGPU Native & Web Demo

This project demonstrates a simple WebGPU triangle using Dawn (Native) and Emscripten (Web) via [WebGPU-distribution](https://github.com/eliemichel/WebGPU-distribution).

## Prerequisites
- CMake (3.14+)
- **Build Web:** Emscripten SDK (activated in terminal) -> `emcmake` in path.
- **Build Native:** C++ Compiler, Python (for Dawn fetching).

## Build for Web (Emscripten)

1.  Activate Emscripten:
    ```bash
    emsdk_env.bat  # Windows
    source ./emsdk_env.sh # Linux/Mac
    ```
2.  Create Build Folder:
    ```bash
    mkdir build_web
    cd build_web
    ```
3.  Configure & Build:
    ```bash
    emcmake cmake ..
    emmake make
    ```
    *(If using Ninja: `emcmake cmake -G Ninja ..` then `ninja`)*

4.  Run:
    Start a local server in `build_web`:
    ```bash
    python -m http.server
    ```
    Open `http://localhost:8000/index.html` in a browser that supports WebGPU (Chrome/Edge Canary or stable with flags).

## Build for Native (Windows/Linux/Mac)

1.  Folder:
    ```bash
    mkdir build
    cd build
    ```
2.  Build:
    ```bash
    cmake ..
    cmake --build . --config Debug
    ```
3.  Run:
    `Debug\triangle.exe`

## Notes
- The Web build uses `main_web.cpp` which handles the async `RequestAdapter` callbacks and `emscripten_set_main_loop`.
- The Native build uses `main.cpp` which uses a simpler flow.


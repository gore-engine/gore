![MSVC, Linux-GCC, Linux-Clang-17](https://github.com/gore-engine/gore/actions/workflows/cmake-multi-platform.yml/badge.svg)

# gore
Gore is a GPU-oriented rendering engine written in C++20. The sample uses Vulkan, AMD Render Pipeline Shaders (RPS) and Dear ImGui.

## Development

All feature work goes through a pull request to `main`. [Rebase onto the latest main and resolve conflicts](CONTRIBUTING.md) before using **Rebase and merge**.

[架构与逐帧流程](docs/architecture.md) · [构建、测试与排障](docs/development.md) · [AI 协作指南](AGENTS.md) · [Claude Code](CLAUDE.md)

Run the CPU tests with CMake 3.20+ and a C++20 compiler. CMake uses an installed Catch2 v3 or downloads a pinned release. This target runs without Vulkan, a window or Git LFS assets.

```sh
cmake -S src/Test -B build/core -DCMAKE_BUILD_TYPE=Debug
cmake --build build/core --config Debug --parallel
ctest --test-dir build/core -C Debug --output-on-failure --no-tests=error
```

For the full engine and `SampleApp`, see the [Windows x64 build notes and platform limitations](docs/development.md).

## Vision
**MAKE GAME ENGINE GREAT AGAIN!**

## Feature goals
1. Persist Draw Call Mode
2. Big Mesh Data Buffer
3. Draw Mesh Cluster
4. Bindless GPU-Driven Scene
5. Direct Storage
6. ALL PLATFORM SUPPORTED!

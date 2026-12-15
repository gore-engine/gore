# 开发与验证

所有功能开发通过独立分支和 PR 合入 `main`。合入前先 rebase 到最新 `origin/main`，解决冲突后重新验证。分支操作和线性合入步骤见[开发与合入规范](../CONTRIBUTING.md)。

从仓库根目录执行命令。改字节流、偏移分配器或资源池，先跑轻量测试。改场景、渲染、窗口或资源加载，还需要在具备图形依赖的环境中运行示例。模块分工见[架构说明](architecture.md)。

## 轻量测试

需要 CMake 3.20+ 和 C++20 编译器。如果 macOS 上没有 CMake，可以用 `python3 -m venv build/venv` 创建本地环境，再执行 `source build/venv/bin/activate` 和 `python -m pip install cmake==3.31.10`。之后新开终端只需再次激活该环境。

[独立配置](../src/Test/CMakeLists.txt) 优先查找已安装的 Catch2 v3，找不到时通过 FetchContent 下载并校验 v3.7.1。若已安装的包缺少 `Catch.cmake`，在配置命令中加 `-DCMAKE_DISABLE_FIND_PACKAGE_Catch2=ON` 可跳过该包。离线时可加 `-DFETCHCONTENT_SOURCE_DIR_CATCH2=/path/to/Catch2` 指向已解压的 Catch2 源码。

```sh
cmake -S src/Test -B build/core -DCMAKE_BUILD_TYPE=Debug
cmake --build build/core --config Debug --parallel
ctest --test-dir build/core -C Debug --output-on-failure --no-tests=error
```

如果更新 Xcode 后 CMake 提示旧 SDK 目录不存在，随后编译器找不到 `<vector>` 等标准头文件，先用 `xcrun --sdk macosx --show-sdk-path` 确认当前 SDK。使用 CMake 3.24+ 时，可执行 `cmake --fresh -S src/Test -B build/core -DCMAKE_BUILD_TYPE=Debug -DCMAKE_OSX_SYSROOT=macosx` 刷新缓存，再运行上面的构建与测试命令。

`goreCoreTests` 复用三组 Catch2 用例，无需 vcpkg、Vulkan、窗口或 LFS 二进制。可在上面的 CTest 命令末尾加 `-R BitWriter` 等名称过滤条件。按标签筛选时，单配置生成器可直接执行 `./build/core/goreCoreTests "[BitWriter]"`。

| 测试源 | 关注点 |
| --- | --- |
| [BitReaderWriterTest.cpp](../src/Test/BitReaderWriterTest.cpp) | 写入字节数、读取位数、小端整数、零容量扩容与越界后的状态 |
| [OffsetAllocatorTest.cpp](../src/Memory/OffsetAllocatorTest.cpp) | 分桶、分配、回收、碎片合并 |
| [PoolHandleTest.cpp](../src/Rendering/PoolHandleTest.cpp) | 创建、查找、销毁和清空资源池 |

## 完整引擎与示例

**优先使用 Windows x64。** 以下步骤根据现有构建脚本整理，尚未在 Windows 上实测。准备 MSVC C++20、Git LFS、CMake 和 Vulkan SDK。运行示例需要支持相应 Vulkan 特性的 GPU 与驱动。

1. 用 `git lfs pull` 拉取当前分支的大文件。用 `git lfs ls-files` 检查纹理、RPS 库和编译器是否已展开，正常文件的标记为 `*`。遇到整库显示删除并伴随同名未跟踪文件时，先检查其他客户端是否还在首次检出。
2. [根配置](../CMakeLists.txt) 在构建目录内初始化 vcpkg，并按 [vcpkg.json](../vcpkg.json) 安装依赖。首次配置需要网络。[着色器脚本](../cmake/ShaderCompile.cmake) 仅在 `glslangValidator` 所在目录找 `dxc`，还会查找 `spirv_cross_core` 和 `spirv-cross` 可执行程序。
3. 先生成 RPSL，再重新配置。原因是 [RpslCompile.cmake](../cmake/RpslCompile.cmake) 在构建期才把 C 文件复制到 `src/Rendering/RPSL/Generated`，而[引擎配置](../src/CMakeLists.txt) 在配置期就收集源文件。该生成目录会被重建。

```sh
cmake -S . -B build/engine -DCMAKE_BUILD_TYPE=Debug -DENABLE_TEST=ON
cmake --build build/engine --config Debug --target Rpsl
cmake -S . -B build/engine -DCMAKE_BUILD_TYPE=Debug -DENABLE_TEST=ON
cmake --build build/engine --config Debug
ctest --test-dir build/engine/sample/gore -C Debug --output-on-failure --no-tests=error
```

[示例配置](../sample/CMakeLists.txt) 用 `add_subdirectory(../src gore)` 引入引擎。完整测试目标叫 `goreTest`，CTest 在该子目录启用。从构建根目录执行可能找不到用例。[TestExampleTest.cpp](../src/Test/TestExampleTest.cpp) 有刻意演示失败的 `0!` 断言，完整套件会收录它。轻量目标只列出上表中的模块。

### 画面验收

使用 Visual Studio 多配置生成器时，从 `build/engine/bin/Debug` 启动 `SampleApp.exe`。单配置的 Windows 构建通常在 `build/engine/bin`。记录平台、构建配置和 Vulkan 验证层的实际输出。

- 检查能否看见 cube、teapot、rock、阴影与 ImGui Demo，标题是否刷新 FPS。
- 用 WASD 移动，E/Q 升降，左 Shift 加速，按住鼠标右键转向，滚轮改变视野。绑定见 [CameraController.cpp](../sample/Scripts/CameraController.cpp)。
- 缩放窗口后再次检查场景与 UI，关闭窗口时检查资源释放和验证层报错。
- 若资源缺失，核对 [Resources.cmake](../cmake/Resources.cmake) 和 [FileSystem.cpp](../src/FileSystem/FileSystem.cpp)。Windows 下应能在运行目录找到 `Resources/GLTF`、`Resources/Textures` 和 `Resources/Shaders/sample`。修改共享 HLSL 头后检查 SPIR-V 是否重新生成，当前自定义命令只显式依赖入口文件。

## 已知构建限制

- [AMD RPS 链接配置](../src/External/AMDRenderPipelineShaders/CMakeLists.txt) 只列出 Windows `.lib`。当前 `USE_RPS=OFF` 仍会触发 RPSL 构建、链接和渲染器中的 RPS 调用。
- Linux 需 X11 开发包。仓库中的 Linux x64 RPS 工具缺少执行位，大小写敏感的文件系统还会区分构建脚本中的 `Shadowmap.hlsl` 与实际的 [shadowmap.hlsl](../src/Shaders/sample/shadowmap.hlsl)。
- macOS 有 Cocoa 与 MoltenVK 相关代码，但 RPSL 脚本为所有 UNIX 环境选择 Linux x64 工具。当前脚本无法直接在 Apple Silicon 上构建完整示例。
- [CI 配置](../.github/workflows/cmake-multi-platform.yml) 列出 Windows 和 Ubuntu，macOS 已注释。检出步骤未开启 LFS，测试步骤从构建根目录运行。核查 CI 时要同时看资源下载情况和实际执行的用例数。

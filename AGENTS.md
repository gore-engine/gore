# Gore 协作指南

Gore 是 C++20 Vulkan 渲染引擎。先用 `git status -sb` 确认分支和已有改动。本文对应 `main`，开发 GPU Scene 前先对照 `origin/dev/GPUScene` 的实现进度。README 的目标列表和早期渲染示例描述了设计方向。

## 分支与 PR

- 所有功能开发必须走 PR。开始改动前切换到独立功能分支，禁止直接向 `main` 提交或推送功能改动。
- 合入前在功能分支执行 `git fetch origin` 和 `git rebase origin/main`，逐个解决冲突并复测。主干前进后重复此流程。
- 按[开发与合入规范](CONTRIBUTING.md)更新 PR。合入时使用 **Rebase and merge**，保持主干线性，禁止引入 merge commit。

## 从任务定位源码

| 任务 | 先看 | 核对 |
| --- | --- | --- |
| 示例场景、输入 | [SampleApp.cpp](sample/App/SampleApp.cpp)、[CameraController.cpp](sample/Scripts/CameraController.cpp) | [App.cpp](src/Core/App.cpp) 中初始化和更新顺序 |
| 对象、组件、层级 | [Scene.cpp](src/Scene/Scene.cpp)、[GameObject.cpp](src/Object/GameObject.cpp)、[Transform.cpp](src/Object/Transform.cpp) | 对象归属、子树销毁、局部与世界变换 |
| 绘制、材质、阴影 | [RenderSystem.cpp](src/Rendering/RenderSystem.cpp)、[DrawStream](src/Rendering/DrawStream/)、[hello_triangle.rpsl](src/Rendering/RPSL/hello_triangle.rpsl) | RPS 节点名、材质 Pass 名、编码与读取顺序 |
| GPU 资源、窗口 | [RenderContext.cpp](src/Rendering/RenderContext.cpp)、[Graphics](src/Graphics/)、[Windowing](src/Windowing/) | 句柄版本、帧内资源、窗口缩放后的重建 |
| 依赖、构建 | [根配置](CMakeLists.txt) → [示例配置](sample/CMakeLists.txt) → [引擎配置](src/CMakeLists.txt) | [vcpkg 清单](vcpkg.json)、[CMake 模块](cmake/) 和 LFS 文件 |

跨模块改动先读[运行流程](docs/architecture.md)。遇到同名函数的注释版本，沿当前调用点追踪。

## 修改与验证

- 延续邻近代码风格。新增 C++ 代码按 [.clang-format](.clang-format) 使用四空格、Allman 花括号、左侧指针符号。只格式化本次改动。
- 引擎和示例通过 CMake glob 收集源码，新增文件后重新配置。第三方代码位于 [External](src/External/)，RPSL 生成的 C 文件会在构建时被覆盖，请改源文件。
- CPU 用例沿用 [TestPrefix.h](src/Test/TestPrefix.h) 和 `ENABLE_TEST`。不依赖窗口和渲染后端的测试可加入[轻量目标的显式源清单](src/Test/CMakeLists.txt)。
- 在仓库根目录运行以下命令。涉及图形、场景或平台时，按[开发指南](docs/development.md)补做对应验证。交付时说明实际跑过的目标、失败项和未验证范围。

```sh
cmake -S src/Test -B build/core -DCMAKE_BUILD_TYPE=Debug
cmake --build build/core --config Debug --parallel
ctest --test-dir build/core -C Debug --output-on-failure --no-tests=error
```

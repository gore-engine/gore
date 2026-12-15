# Gore 从启动到画面

本文按 `main` 的 `a1d1b8f` 追踪实际调用。构建和验证命令见[开发指南](development.md)。

## 一帧如何执行

[main.cpp](../sample/main.cpp) 创建 `SampleApp`，以 1920 × 1080 启动 [App::Run](../src/Core/App.cpp)。引擎依次初始化 GLFW 和窗口、输入、渲染器、示例场景、计时器。示例初始化时已经能使用渲染上下文，访问 [GetDeltaTime](../src/Core/Time.cpp) 要等到计时器创建之后。

| 顺序 | 入口 | 关键行为 |
| --- | --- | --- |
| 1 | [Window::ShouldClose](../src/Windowing/Window.cpp) | 轮询 GLFW 事件，窗口尺寸变化经 App 转发给 RenderSystem |
| 2 | [Time](../src/Core/Time.cpp) 和 [GLFWInputSystem](../src/Input/GLFW/GLFWInputSystem.cpp) | 更新帧时间和输入设备状态 |
| 3 | [SampleApp::Update](../sample/App/SampleApp.cpp) | 更新标题 FPS，依次调用 Preupdate、UpdateImpl、PostUpdate、PreRender。此时场景尚未更新 |
| 4 | [Scene::Update](../src/Scene/Scene.cpp) | 遍历所有注册场景。每个 [GameObject](../src/Object/GameObject.cpp) 按组件添加顺序，首次先 Start 再执行当帧 Update |
| 5 | [RenderSystem::Update](../src/Rendering/RenderSystem.cpp) | 收集活动场景的绘制数据，执行 RPS 图、ImGui 和呈现 |
| 6 | [App::Run](../src/Core/App.cpp) | 调用 EndofFrame，再用 MicroProfileFlip 标记帧结束 |

退出时先停止计时，再由 `SampleApp::Shutdown` 删除示例场景，此后关闭渲染、输入、窗口、GLFW 和 MicroProfile。场景组件需要释放的渲染资源应在设备销毁前处理。

## 从模型到一次绘制

1. **场景与资源。** [SampleApp::Initialize](../sample/App/SampleApp.cpp) 创建 MainScene、主相机、方向光和 cube、teapot、rock 三个对象。[MeshRenderer::LoadMesh](../src/Rendering/Components/MeshRenderer.cpp) 委托 [RenderContext](../src/Rendering/RenderContext.cpp) 在资源目录的 `GLTF` 下找模型。[GLTFLoader](../src/Utilities/GLTFLoader.cpp) 用 tinygltf 读取 ASCII glTF。
2. **筛选与排序。** [RenderSystem::PrepareDrawData](../src/Rendering/RenderSystem.cpp) 每帧清空绘制表，分别收集 `ForwardPass` 和 `ShadowCaster`，两次都传入 `m_RpsMaterial.forward` 覆盖材质。[Draw.cpp](../src/Rendering/DrawStream/Draw.cpp) 跳过无效 MeshRenderer，按 Pass 名筛选，再按管线、绑定组与缓冲区等状态排序。模型不显示时，先检查顶点和索引缓冲区句柄及计数。
3. **编码与回放。** [DrawStream.cpp](../src/Rendering/DrawStream/DrawStream.cpp) 把状态掩码和对应字段编码成字节流。回放时按相同顺序读取字段、绑定资源并录制 Vulkan 命令。改字段时一起检查 [DrawStateMask](../src/Rendering/DrawStream/DrawStream.h)、写入和读取三处。这里的通用 `Write<T>` / `Read<T>` 复制内存表示，写入计数以字节为单位，读取进度以位为单位。
4. **渲染图。** [RpsSystem.cpp](../src/Rendering/RenderPipelineShader/RpsSystem.cpp) 选择 [hello_triangle.rpsl](../src/Rendering/RPSL/hello_triangle.rpsl) 的 `main`。图先清理交换链图像，再执行下表中的节点。[RenderSystem.cpp](../src/Rendering/RenderSystem.cpp) 的 `CreateRpsRuntimeDeivce` 注册同名回调，回调通过 `DrawRenderer` 找到对应绘制流。

| RPS 节点 | 绘制表中的 Pass | 资源和着色器 |
| --- | --- | --- |
| Shadowmap | ShadowCaster | 写入 1024 × 1024 D32 深度图，[shadowmap.hlsl](../src/Shaders/sample/shadowmap.hlsl) |
| ForwardOpaque | ForwardPass | 读取阴影图，绑定临时描述符集，写入交换链图像，[SimpleLit.hlsl](../src/Shaders/sample/SimpleLit.hlsl) |

`RunRpsSystem` 在图执行后单独绘制 ImGui，再提交呈现。图未就绪时会提前返回。排查黑屏可依次检查 RPS 初始化、活动场景、两个 Pass 的绘制流和交换链。窗口缩放由 `OnResize` 重建交换链、深度缓冲和 ImGui 帧缓冲。

## 生命周期与模块边界

- [Scene](../src/Scene/Scene.cpp) 构造时自动注册并成为活动场景，析构时删除持有的对象。所有场景都更新，绘制收集只看活动场景。[Camera::Main](../src/Object/Camera.cpp) 是全局指针，多场景切换要单独检查相机。
- 每个对象自动拥有唯一 [Transform](../src/Object/Transform.cpp)。`SetParent` 默认重算局部变换以保留世界位姿。`DestroyMultipleObjects` 会立即摘除并删除整棵子树，在更新循环中增删对象可能使迭代器失效。
- [Graphics](../src/Graphics/) 管理 Vulkan 实例、设备和交换链。[RenderContext](../src/Rendering/RenderContext.h) 管理缓冲区、纹理、管线及绑定组。[Pool](../src/Rendering/Pool.h) 复用槽位，[Handle](../src/Rendering/Handle.h) 携带索引和版本号。销毁后不要复用旧句柄。

## 继续开发前值得核查的两处

- **绘制状态切换。** 当前编码器只在首条绘制后赋值 `lastDraw`，回放根据 `mask.indexCount` 选择索引绘制。可先抽出无需 Vulkan 的解码测试，验证 A → B → A 的状态回切和连续相同索引数的两次绘制。
- **GPU Scene。** `origin/dev/GPUScene` 在 `d6e0559` 时比上述基线多 29 个提交，包含几何池、材质池、句柄分配和场景数据构建草稿。该版本的 `ConstructGPUSceneData` 仍有待填充的输出逻辑。接续前用 `git diff --stat HEAD...origin/dev/GPUScene` 核对现状，同时查看 GLM 和 ImGui 配置变化。[UGB 设计](../src/Rendering/UnifiedGeometryBuffer/UGB.md) 和[早期渲染示例](../src/Rendering/GoreRenderingExample.md) 可用来了解意图。

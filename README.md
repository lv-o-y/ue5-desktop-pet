# Desktop Pet

**把一份 UE5 打包出来的游戏窗口，改造成会待在桌面上的宠物。**

![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.8-0e1128?logo=unrealengine)
![C++](https://img.shields.io/badge/C%2B%2B-blue?logo=cplusplus)
![Win32](https://img.shields.io/badge/Platform-Win32-0078D4?logo=windows)
![License](https://img.shields.io/badge/License-MIT-green)

![Demo](docs/demo.gif)

---

## 这是什么

一个 Windows 桌面宠物：UE5 负责渲染与逻辑，Win32 负责把它变成"桌面上的一个窗口"。

**当前版本 v0.3（收尾中）**：

- **无边框**：去掉标题栏与系统边框，只留一块画面
- **始终置顶**：`HWND_TOPMOST`，不被其他窗口盖住
- **半透明**：`LWA_ALPHA` 220，背景透出桌面
- **可拖动**：按住顶部 40px 或四周 10px 的边缘区域拖走整个窗口
- **四态状态机**：`Idle` / `Walking` / `Happy` / `Sleeping`，会自己走、待机、被点击后开心、没人理会打盹
- **程序动画**：眼睛会眨，尾巴会摆（没有导入骨骼动画）
- **点击反馈**：变色、放大、音效、粒子
- **双击换形态**：在立方体和球之间切换
- **滚轮缩放**：0.3× 到 5×
- **右键菜单**：弹出「退出」按钮，点击结束程序

> 角色目前还是 `Engine/BasicShapes` 的方块/球，加上两只球眼睛和锥形尾巴——没有导入美术资产。
>
> GIF 是桌面录屏裁切后的版本：窗口是 `LWA_ALPHA` 半透明的，背景能透出桌面。

---

## 快速开始

### 环境

| 依赖 | 版本 |
| --- | --- |
| Windows | 10 / 11 |
| Unreal Engine | 5.8.3 |
| Visual Studio | 2022 或更新（需 *Game development with C++* 工作负载；实测 VS 18 / MSVC 14.52） |
| 磁盘 | 编译期约 12 GB（`Intermediate/` + `Binaries/` 占大头） |

### 编译

```bat
git clone https://github.com/lv-o-y/ue5-desktop-pet.git
cd ue5-desktop-pet
```

1. 右键 `MyProjects.uproject` → **Generate Visual Studio project files**
2. 打开 `MyProjects.sln`，配置选 **Development Editor / Win64**，生成
3. 双击 `MyProjects.uproject` 启动编辑器，按 **Play**

命令行编译（编辑器需先关闭，`-WaitMutex` 会互斥）：

```bat
Engine\Build\BatchFiles\Build.bat MyProjectsEditor Win64 Development ^
  -Project="<绝对路径>\MyProjects.uproject" -WaitMutex
```

### 操作

| 操作 | 效果 |
| --- | --- |
| 左键点击宠物 | 进入 Happy：变绿、放大 1.2×、播放音效与粒子 |
| 左键双击 | 在方块和球之间切换形态 |
| 滚轮 | 缩放（0.3×–5×） |
| 右键 | 弹出菜单，点「退出」结束程序 |
| 按住顶部或四周边缘拖动 | 移动窗口 |
| 15 秒不互动 | 入睡；5–15 秒后自己醒来 |

### 打包

```bash
Engine\Build\BatchFiles\RunUAT.bat BuildCookRun ^
  -project="<绝对路径>\MyProjects.uproject" ^
  -noP4 -platform=Win64 -clientconfig=Development ^
  -cook -build -stage -pak -archive -archivedirectory="<输出目录>"
```

打包产物启动时是全屏/普通窗口，**窗口改造发生在 `BeginPlay`**，所以会看到它在启动后一两秒内变成桌宠外观。

---

## 项目结构

```text
MyProjects/
├── MyProjects.uproject
├── Config/
│   ├── DefaultEngine.ini        # GameDefaultMap 指向 /Game/NewMap
│   └── DefaultGame.ini
├── Content/
│   ├── NewMap.umap              # 场景：宠物 Actor + 灯光
│   ├── WBP_PetMenu.uasset       # 右键菜单（控件蓝图）
│   ├── NewNiagaraSystem.uasset  # 点击粒子
│   └── Windows_Ding.uasset      # 点击音效
├── Source/
│   ├── MyProjects.Target.cs
│   ├── MyProjectsEditor.Target.cs
│   └── MyProjects/
│       ├── MyProjects.Build.cs          # Core / Engine / InputCore / Niagara / UMG + Slate / SlateCore
│       ├── MyProjects.cpp / .h          # 模块入口
│       ├── MyActorAA2.cpp / .h          # ★ 桌宠主体：组件、状态机、窗口改造
│       ├── AFlickerLight.cpp / .h       # 呼吸灯（场景装饰）
│       └── MyActorAAA.cpp / .h          # 早期练习 Actor（无逻辑）
└── docs/demo.gif                        # 演示 GIF
```

`AMyActorAA2` 同时承担三件事：**生成自身**（Mesh 组件）、**驱动状态机**（Tick）、**改造宿主窗口**（BeginPlay 里的 Win32 代码）。

---

## 实现要点

以下几条是这个项目真正的技术内容。每条都记录了「试过什么、为什么不行、最后怎么解决」。

### 1. 从 Slate 拿到原生窗口句柄

UE 的窗口是 Slate 层的 `SWindow`，Win32 API 要的是 `HWND`，中间隔了一层：

```cpp
TSharedPtr<SWindow> Window = GEngine->GameViewport->GetWindow();
TSharedPtr<FGenericWindow> Native = Window->GetNativeWindow();
HWND hwnd = static_cast<HWND>(Native->GetOSWindowHandle());
```

`FGenericWindow` 是跨平台抽象，`GetOSWindowHandle()` 返回 `void*`，Windows 上就是 `HWND`。

**坑**：不链接 `Slate` / `SlateCore` 时，`GetNativeWindow` 链接期报 `LNK2019`；漏了 `UMG` 时，`UUserWidget` / `CreateWidget` 也会报 `LNK2019`。最终的模块依赖：

```csharp
PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Niagara", "UMG" });
PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
```

- `UMG`：右键菜单的 `UUserWidget`
- `Niagara`：点击粒子
- `Slate` / `SlateCore`：`SWindow` / `FGenericWindow`

### 2. 去边框：清样式位，再刷新

```cpp
LONG_PTR style = GetWindowLongPtr(hwnd, GWL_STYLE);
style &= ~(WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
style |= WS_POPUP;
SetWindowLongPtr(hwnd, GWL_STYLE, style);
SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
```

`WS_CAPTION` 会画出标题栏（它本身就是 `WS_BORDER | WS_DLGFRAME` 的组合），`WS_POPUP` 声明这是弹出型窗口。只清 `WS_CAPTION` 不加 `WS_POPUP`，窗口仍带着边框；两者配合才是干净的无边框窗口。

`SWP_FRAMECHANGED` 不能漏——只改 `GWL_STYLE` 不触发重绘，窗口外观不会立即更新。

### 3. 拖动：为什么不能用 `HTCAPTION`

最省事的做法是让 `WM_NCHITTEST` 返回 `HTCAPTION`，交给系统处理拖动。**但这条路是死的**：

返回 `HTCAPTION` 后，系统会进入自己的模态拖动循环，**游戏线程在这个过程中被阻塞**。表现是：一按住窗口，宠物就僵住不动，松手才恢复。

最终改为自己实现拖动，且不进模态循环：

```cpp
case WM_LBUTTONDOWN:  // 命中标题区 → SetCapture，记录起点
case WM_MOUSEMOVE:    // 按位移调 SetWindowPos，逐帧移动
case WM_LBUTTONUP:    // ReleaseCapture
```

窗口过程通过 `SetWindowLongPtr(hwnd, GWLP_WNDPROC, ...)` 挂钩，链回原始 `WndProc`，不影响 UE 自己的消息处理。

**另一个坑**：拖动区不能是整块画面。中间区域要留给 UE 的点击交互（`bEnableClickEvents`），所以只在**顶部 40px + 四周 10px**的边框区接管拖动。另外 UE 是用 Raw Input 读鼠标的，与窗口消息是两条并行的路——整块接管会让"拖窗口"和"转视角"互相打架。

**捕获也会丢**：拖动时 `SetCapture` 会被 Alt+Tab 之类的操作抢走，`WM_LBUTTONUP` 可能收不到，`GDragging` 就卡在 `true`，鼠标一动窗口就乱跑。现在有两道保险：收到 `WM_CAPTURECHANGED` 就清 `GDragging`；`WM_MOUSEMOVE` 里再查一次 `wParam & MK_LBUTTON`，左键已经不在了也清掉。

### 4. 半透明的三种方案，和为什么只能选第一种

| 方案 | API | 结果 |
| --- | --- | --- |
| 整体 alpha | `SetLayeredWindowAttributes(..., LWA_ALPHA)` | ✅ 采用。256 级整体透明度 |
| 色键 | `SetLayeredWindowAttributes(..., LWA_COLORKEY)` | ❌ 只按颜色抠，物体暗面与背景色相近，被误抠成洞 |
| 逐像素 alpha | 分层窗口 `UpdateLayeredWindow` | ❌ **UE5 独立程序根本编译不进去** |

逐像素透明失败的根因：UE5 的逐像素透明依赖 `ALPHA_BLENDED_WINDOWS` 宏，该宏在**独立（standalone / packaged）程序里为假**，相关代码整段被预处理器剔除。这是引擎构建配置层面的限制，应用层绕不过去。

**结论**：接受 `LWA_ALPHA` 的整体淡化——模型和背景一起淡。这是当前工程约束下的最优解，不是偷懒。

### 5. 输入模式：让点击落到 Actor 上

桌宠不能锁鼠标，又要能点。三处配合：

```cpp
PC->bShowMouseCursor = true;
PC->bEnableClickEvents = true;      // 允许 Actor 收到点击
PC->bEnableMouseOverEvents = true;

FInputModeGameAndUI Mode;
Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
Mode.SetHideCursorDuringCapture(false);
PC->SetInputMode(Mode);
```

缺任何一条，点击都会落到空白处或被视口吃掉。右键要额外登记：

```cpp
PC->ClickEventKeys.AddUnique(EKeys::RightMouseButton);   // UE 默认只把左键算点击事件
```

### 6. 滚轮缩放：`WM_MOUSEWHEEL` 的数据在 `wParam`

```cpp
short delta = GET_WHEEL_DELTA_WPARAM(wParam);   // 不是 lParam 的高 16 位
const float k = (delta > 0) ? 1.15f : (1.0f / 1.15f);
GPet->UserScale = FMath::Clamp(GPet->UserScale * k, 0.3f, 5.0f);
GPet->ApplyScale();
```

`UserScale` 是滚轮给的「基准尺寸」。Happy 时在它上面乘 1.2 倍显示，2 秒后回到基准；不能把当前显示尺寸存回 `UserScale`，否则开心时滚一下会把基准污染。

### 7. 右键菜单：UMG 布局是「父容器分槽」

菜单是一个控件蓝图 `WBP_PetMenu`：

- 设计器里的控件树：`WBP_PetMenu → 画布面板（根）→ 尺寸框（180×60）→ Button_33 → 文本`
- C++ 侧用 `FClassFinder<UUserWidget>` 加载 `/Game/WBP_PetMenu`，右键点击时 `CreateWidget` + `AddToViewport`
- 按钮的 `On Clicked` 蓝图节点连到 `Quit Game`（内部是 `UKismetSystemLibrary::QuitGame`）

**布局的坑**：把 `Button` 当根会占满全屏——根控件没有父容器给它分槽，`AddToViewport` 时被视口拉满。套一层 `SizeBox` 也没用（宽高重载只是「期望尺寸」），再套一个 `CanvasPanel` 当根，`SizeBox` 才从画布的槽里拿到 180×60。一句话：**控件的大小是父容器通过 Slot 分下来的，不是控件自己喊的**。

### 8. 眨眼、尾巴和换形态

- **眨眼**：两个计时器——`BlinkIntervalTimer` 每 3 秒触发，`BlinkTimer` 把眼睛的 Z 轴缩到 0.02 保持 0.15 秒。
- **尾巴**：`Tick` 里把 `FMath::Sin(t * 3.0f) * 10.0f` 叠加在 90° 的基准朝向上。
- **双击换形态**：用 `GetTimeSeconds()` 和成员 `LastClickTime` 比较，间隔小于 0.3 秒算双击；在同一个 `Mesh` 组件上 `SetStaticMesh(CubeMesh / SphereMesh)`，再重建动态材质实例。不要换组件指针——旧的不会消失，眼睛和尾巴还挂在旧 Mesh 下。`LastClickTime` 必须是成员变量，写成函数内局部变量会让双击永远不触发。

---

## 状态机

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Walking: 2s 后
    Walking --> Idle: 3s 后
    Idle --> Happy: 左键点击
    Walking --> Happy: 左键点击
    Sleeping --> Happy: 左键点击
    Happy --> Idle: 2s 后
    Idle --> Sleeping: 15s 无人互动
    Walking --> Sleeping: 15s 无人互动
    Sleeping --> Idle: 5~15s 后自己醒

    Idle: 白色 / 眨眼
    Walking: 沿 Y 轴移动，±120 掉头 / 偏暗蓝
    Happy: 放大 1.2× / 绿色 / 音效 + 粒子
    Sleeping: 深蓝 / 停着打盹
```

状态机写在 `Tick` 里，用 `StateTimer += DeltaTime` 计时——**不是**帧数，所以换帧率动画速度不变。`NoOneCaresTimer` 是“没人理”的计时，每次左键点击归零。颜色由动态材质实例按状态切换。

---

## 已知限制

- **窗口矩形内全不透明**：方块之外的黑色区域仍然是窗口的一部分，只是整体 alpha 淡了。真正的"抠像"需要逐像素透明，UE5 独立程序不支持。
- **占位模型**：角色是 `Engine/BasicShapes` 拼出来的，没有导入美术资产；眼睛和尾巴的“动画”是缩放与旋转。
- **单宠物**：全局 Win32 状态（`static` 变量）决定了只支持一个窗口。
- **仅 Windows**：Win32 路径不可移植。
- **右键菜单还没收全**：目前只有「退出」；点别处不会自动收起。

---

## Roadmap

- [x] **动态材质**：每个组件各自建实例，状态变化时用 `SetVectorParameterValue` 改颜色
- [x] **右键退出菜单**（UMG）
- [ ] 菜单继续完善：`×` 关闭、点空白处自动关闭、改数值按钮
- [ ] 系统托盘图标
- [ ] 骨骼动画 / 换成真正的角色模型
- [ ] 多宠物 / 宠物间互动
- [ ] 打包体积优化（Development 配置约 1 GB，Shipping 会小很多）

---

## 关于作者

生态学专业本科生，自学 UE5 与 C++，目标岗位游戏客户端开发。

这个项目的定位是**第一个完整闭环**：从建工程、写 C++、改窗口、打包、到演示视频，全流程走一遍。技术深度有限，但它是一个真正给人用的作品——每个坑都尽量写在上面的「实现要点」里：哪里试过、为什么不行。

---

## License

[MIT](LICENSE)

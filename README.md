# 日程管理与遗忘曲线复习排程系统

> 大一课程作品 · C++20 / Dear ImGui 桌面应用 + 网页版
> **作品定位**：不是又一个待办清单，而是把「课表日程管理」与「基于艾宾浩斯遗忘曲线的智能复习排程」结合的学生时间管理工具 —— 让「什么时候复习」由算法决定，而不是靠意志力。

---

## 🌐 在线体验（无需安装）

**直接打开 [`index.html`](index.html) 即可使用**，或部署后通过网址访问。

部署后的地址形如：`https://<你的用户名>.github.io/schedule-manager/`

网页版功能与桌面版完全一致：

| 功能 | 桌面版 | 网页版 |
|---|---|---|
| 日程增删改 | ✅ | ✅ |
| 周视图时间网格 | ✅ | ✅ |
| 日视图 + 空闲查询 | ✅ | ✅ |
| 时间冲突检测 | ✅ | ✅ |
| 遗忘曲线 5 轮复习 | ✅ | ✅ |
| 番茄钟 + 统计 | ✅ | ✅ |
| 本地持久化 | JSON 文件 | localStorage |

> 网页版为**纯前端单文件**，零依赖、零后端，双击 `index.html` 或用任意静态服务器即可运行。

---

## 一、界面预览（网页版）

| 周视图 | 统计面板 | 复习计划 |
|---|---|---|
| ![周视图](screenshot.png) | ![统计](screenshot-stats.png) | ![复习](web-review.png) |

> 以上为在线体验版的真实截图，与 [在线访问链接](https://zjq919191.github.io/schedule-manager/) 完全一致。
> 桌面版（C++ + Dear ImGui）采用相同的设计系统与布局，见 `src/`。

---

## 二、功能

| 模块 | 说明 | 状态 |
|---|---|---|
| 日程管理 | 标题 / 日期 / 开始时间 / 时长 / 分类 / 优先级 / 备注，完整增删改 | ✅ |
| 周视图 | 7 列 × 8:00–23:00 时间网格，分类着色、今日高亮、点击空白格快速填时间 | ✅ |
| 日视图 | 按小时列出当天安排，一键查找最近空闲时段 | ✅ |
| **冲突检测** | 新增日程时实时检测时间重叠，黄色警示框提示冲突对象 | ✅ |
| **遗忘曲线复习排程** | 选中学习任务，一键生成 +1/+2/+4/+7/+15 天共 5 轮复习，逾期红色高亮 | ✅ |
| **番茄钟** | 25 分钟专注计时，完成后自动记入统计 | ✅ |
| **统计面板** | 本周完成率、分类时间分配、近 7 天完成柱状图、专注总时长 | ✅ |
| 本地持久化 | 日程与专注记录分别存 JSON，退出自动保存 | ✅ |

### 后续可扩展

- [ ] 数据导出 CSV
- [ ] 深色/浅色主题切换
- [ ] 键盘快捷键
- [ ] 周报自动生成

---

## 三、设计说明

### 设计系统

集中式设计令牌（`src/main.cpp` 的 `namespace tk`），避免颜色散落：

| 令牌 | 色值 | 用途 |
|---|---|---|
| `Bg` | `#12141A` | 页面底色 |
| `Panel` | `#1A1D26` | 侧栏 / 顶栏 |
| `Card` | `#222633` | 卡片 / 输入框 |
| `Border` | `#2E3440` | 描边 / 分隔线 |
| `Text` | `#E4E8F0` | 主文字 |
| `Dim` | `#8B93A7` | 次要文字 |
| `Accent` | `#5B8DEF` | 主色（学习 / 操作） |
| `Success` | `#4ADE80` | 完成 / 课程 |
| `Warning` | `#FBBF24` | 冲突 / 生活 |
| `Danger` | `#F87171` | 逾期 |
| `Purple` | `#A78BFA` | 其他 |

### 视觉层级

- **字体四级**：14px（辅助）→ 17px（正文）→ 20px（标题）→ 30px（数字强调）
- **顶栏**：左侧作品名 + 日期，中部三张统计卡片，右侧番茄钟，2px 主色顶线
- **列表项**：左侧 3px 分类色条 + 悬停/选中背景，14px 时间戳与标题分层
- **周视图**：任务块圆角 5px + 左侧色条，完成态降低透明度，选中态黄色描边

### 交互细节

- 点击周视图空白格 → 自动填入该日该小时到表单
- 任务块悬停 → Tooltip 显示完整信息（时间范围、分类、优先级、备注）
- 冲突实时预览 → 输入时即提示，不必等提交
- 番茄钟运行态 → 计时数字变绿

---

## 四、环境要求

| 组件 | 已验证版本 |
|---|---|
| g++ | 16.2.0（MinGW-w64 UCRT，`C:\Mingw-w64\mingw64\bin`） |
| CMake | 4.4.4 |
| Ninja | 1.13.2 |
| 系统 | Windows 10 / 11（需要 OpenGL 3.3） |

依赖（GLFW 3.4、Dear ImGui v1.91.5、nlohmann/json 3.11.3）已放入 `third_party/`，**配置阶段不联网**。

---

## 五、构建与运行

### 一键构建

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

### 手动构建

```powershell
$env:Path = "C:\Mingw-w64\mingw64\bin;$env:Path"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### 运行

```powershell
.\build\ScheduleManager.exe
```

### 演示技巧

```powershell
# 启动时直接打开指定标签页（0=周视图 1=日视图 2=复习计划 3=统计）
$env:SM_TAB = "3"; .\build\ScheduleManager.exe

# 载入演示数据
Copy-Item tools\demo_data.json  build\schedule_data.json -Force
Copy-Item tools\demo_focus.json build\focus_data.json    -Force
```

### 依赖丢失时

```powershell
powershell -ExecutionPolicy Bypass -File tools\fetch_deps.ps1
```

### 生成比赛提交包

```powershell
powershell -ExecutionPolicy Bypass -File tools\pack_submit.ps1
```

输出到 `submit/`：

| 文件 | 内容 | 体积 |
|---|---|---|
| `03_源代码.zip` | 完整可编译工程（含 third_party，离线可构建），已剔除 build 产物与个人数据 | ~3 MB |
| `04_可执行程序.zip` | exe + 演示数据 + 使用说明.txt，双击即用 | ~1.1 MB |

---

## 六、代码结构

```
schedule-manager/
├── CMakeLists.txt          # 构建配置
├── build.ps1               # 一键构建
├── src/
│   ├── model.h             # 数据模型 ScheduleItem / FocusSession
│   ├── date.h              # 日期工具（days_from_civil 算法）
│   ├── scheduler.h/.cpp    # 冲突检测 + 空闲时段 + 遗忘曲线排程
│   ├── store.h/.cpp        # JSON 读写持久化
│   └── main.cpp            # 设计系统 + 界面 + 主循环
├── third_party/            # GLFW / ImGui / json 源码
├── submit/                 # 打包输出（由 pack_submit.ps1 生成）
└── tools/
    ├── fetch_deps.ps1      # 依赖下载
    ├── pack_submit.ps1     # 生成提交压缩包
    ├── manual.txt          # 使用说明正文
    ├── demo_data.json      # 演示日程
    ├── demo_focus.json     # 演示专注记录
    ├── shot.ps1            # 自动截图
    └── verify_tabs.ps1     # 四个标签页冒烟测试
```

### 核心算法（答辩可用）

**1. 冲突检测** — 日程转 `[start, start+duration)` 区间，重叠充要条件：
`a.start < b.end && b.start < a.end`，O(n)。

**2. 最近空闲时段** — 当天日程按开始时间排序后游标扫描，找第一个长度 ≥ 目标的空隙，O(n log n)。

**3. 遗忘曲线排程** — 艾宾浩斯曲线表明新学内容在 1/2/4/7/15 天后复习留存率最高；据此生成 5 条复习任务，时长压缩为原任务 50%（最低 15 分钟）。

**4. 星期计算** — Howard Hinnant 的 `days_from_civil`，把公历日期转为自 1970-01-01 的天数偏移，规避时区与 `<chrono>` 日历实现差异。

---

## 七、参赛要点

**作品故事**
> 学生不是不想复习，而是**记不住该在什么时候复习**。本作品把艾宾浩斯遗忘曲线固化成可执行的日程：新建学习任务后，系统自动排出 5 轮复习，并用颜色区分「逾期 / 今天 / 待复习」。时间管理从「靠自觉」变成「靠系统」。

**现场演示流程（3 分钟）**

1. 新建「高数第三章」→ 周视图出现彩色时间块
2. 再建一条与之重叠的任务 → 侧栏立刻弹出黄色冲突提示
3. 切「复习计划」→ 一键生成 5 轮复习
4. 切回周视图 → 看到复习任务自动排布在后续几天
5. 切「统计」→ 展示完成率、分类时间分配、7 天柱状图
6. 点开番茄钟 → 强调「专注时长也被记录」

**差异化对比**

| 普通待办 App | 本作品 |
|---|---|
| 用户自己决定何时复习 | 遗忘曲线决定复习时机 |
| 只有列表 | 周/日双视图 + 时间网格 |
| 无冲突概念 | 实时时间冲突检测 |
| 无反馈 | 完成率、时间分配、专注时长统计 |

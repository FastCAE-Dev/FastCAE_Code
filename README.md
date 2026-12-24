<h1 align="center">横梁设计与选型系统</h1>

<p align="center"><strong>基于 FastCAE 几何建模版的二次开发</strong></p>
<p align="center">
  <a href="#功能特性">功能特性</a> ·
  <a href="#快速开始">快速开始</a> ·
  <a href="#安装教程">安装教程</a> ·
  <a href="#使用教程">使用教程</a> ·
  <a href="#项目贡献者">项目贡献者</a>
</p>

给定跨度、材料和载荷，**这根横梁会下弯多少？如果挠度超限，换哪个截面更省料？**

我们在 FastCAE 几何建模版（`APPGeomOCC`）中新增了 **横梁设计** 面板。用户可以在同一窗口建立原梁、调用 OpenRadioss 求解、查看三维云图，再从给定的候选截面中选出满足全部工况挠度要求且截面积最小的方案。

| 三维应力云图 · 弯曲正应力（MPa） | 三维挠度云图 · 竖向下挠量（mm） |
| :---: | :---: |
| [![原梁弯曲正应力云图，跨中上缘受压、下缘受拉](docs/images/beam-stress.png)](docs/images/beam-stress.png) | [![原梁挠度云图，黑线标出最大下挠所在截面](docs/images/beam-deflection.png)](docs/images/beam-deflection.png) |

两图来自同一根跨度 1200 mm 的钢梁。跨中施加 1500 N 后，上缘最大压应力约为 **−36 MPa**，下缘最大拉应力约为 **+36 MPa**，最大下挠约为 **0.864 mm**。点击图片可查看原图。

## 功能特性

- **参数设置**　输入跨度、截面宽高和挠度限值，选择材料，实时查看截面积和惯性矩。支持保存参数和原地更新三维模型。
- **载荷设置**　新增、复制或删除独立工况，选择单堆或双堆均分，支持 N、kN 和 kg 换算，以及跨中、三分之一跨、四分之一跨快速定位。
- **求解计算**　调用 OpenRadioss 逐工况求解，显示最大节点挠度、位置和限值判定。可直接在原梁上切换应力与挠度云图。
- **尺寸推荐**　自定义候选截面的宽度和高度。先筛选全部工况均合格的截面，再按面积从小到大排序。面积相同时，优先选择最大挠度更小的方案。
- **结果展示**　对比原梁和候选截面，查看各工况的挠度裕量。在挠度、弯矩和下缘弯曲应力曲线上移动鼠标，可读取沿梁各处的数值。
- **报告导出**　生成可用浏览器打开的 HTML 报告和同名 CSV 数据表。选择 OpenRadioss 求解时，可将原梁各工况的两类云图嵌入报告。

## 快速开始

**第一次在这台电脑上运行？** 请先完成[安装教程](#安装教程)。仓库提供源码和启动脚本，编译工具、Win64 依赖、Microsoft MPI 和 OpenRadioss 需要另行准备。

环境就绪后，双击 [08 横梁设计一键编译启动.cmd](FastCAE-Windows/启动/08%20横梁设计一键编译启动.cmd)，或在仓库根目录打开 PowerShell 运行以下命令。

```powershell
& '.\FastCAE-Windows\启动\08 横梁设计一键编译启动.cmd'
```

脚本会同步本地源码、编译、部署并启动 **FastCAE-GeomOCC**。如果提示旧窗口占用文件，请保存工程并正常关闭旧窗口，脚本会继续执行。

1. 点击顶部 **横梁设计**，在 **参数设置** 中保留默认值，点击 **生成 / 更新原梁模型**。
2. 在 **载荷设置** 中确认单堆总载荷为 **1500 N**，距左端 **600 mm**。
3. 进入 **求解计算**，点击 **开始求解**。出现「超限」是本例的预期结果。点击 **三维应力云图** 或 **三维挠度云图** 查看原梁。
4. 进入 **尺寸推荐**，保留默认候选，点击 **计算推荐尺寸**。应推荐 **30 × 60 mm** 截面，最大挠度约 **0.500 mm**。

已经部署且源码没有变化时，双击 [01 几何建模.cmd](FastCAE-Windows/启动/01%20几何建模.cmd) 即可直接启动。拉取新代码或修改源码后，请重新运行 **08**。

## 安装教程

在 Windows x64 上使用 Git 克隆仓库。源码已展开，无需初始化子模块。08 脚本通过 Git 查找源码，请保留 `.git` 目录。

```powershell
git clone https://github.com/FastCAE-Dev/FastCAE_Code.git
Set-Location .\FastCAE_Code
```

| 准备项 | 本项目验证环境或放置位置 |
| --- | --- |
| 编译工具 | Visual Studio 2022 的「使用 C++ 的桌面开发」、Qt 5.14.2 `msvc2017_64`、CMake、Ninja、Python 3.12 |
| FastCAE 第三方库 | `FastCAE-Windows\Tools\Win64\` |
| Microsoft MPI 运行库及许可文件 | `FastCAE-Windows\MSMPI\Extracted\` |
| OpenRadioss 完整求解器目录 | `FastCAE-Windows\Run\APPRadioss\bin\OpenRadioss\` |

**[打开 Windows 安装指南](FastCAE-Windows/README.md)**，按顺序下载依赖、核对路径并运行自检。完成后回到[快速开始](#快速开始)。只使用横梁设计功能时，无需另行编译结构仿真应用。

## 使用教程

### 1. 建立原梁，设置载荷

以下用一个两端简支、跨中受力的实心矩形梁演示。尺寸按 **跨度 × 宽度 × 高度** 填写。

| 页面 | 本例输入 | 操作要点 |
| --- | --- | --- |
| 参数设置 | 1200 × 30 × 50 mm，Q235 钢，挠度限值 0.6 mm | 确认弹性模量为 200000 MPa。修改尺寸后再次点击 **生成 / 更新原梁模型**。 |
| 载荷设置 | 单堆，1500 N，距左端 600 mm | 点击 **跨中** 可自动定位。载荷位置从左支座量起，求解时应位于两支座之间。 |

<details>
<summary>查看实际界面 · 参数设置与载荷设置</summary>

| 参数设置 | 载荷设置 |
| :---: | :---: |
| ![设置跨度、宽高、材料和挠度限值，生成原梁](docs/images/beam-parameters.png) | ![单堆工况，总载荷 1500 N，位置为跨中](docs/images/beam-loads.png) |

</details>

要比较两种摆放方式，可复制该工况，改为 **双堆均分**，左堆位置填 **300 mm**。系统会在 300 mm 和 900 mm 处各施加 **750 N**。两个工况分别计算，载荷不会叠加。下文的对照结果只使用原来的单堆工况。

### 2. 求解并读懂云图

在 **求解计算** 中点击 **开始求解**。页面默认选中最大挠度对应的工况，可通过 **查看工况** 切换。

- **应力云图** 中，蓝色表示受压，红色表示受拉，绿色接近零。色标 `Sxx` 表示梁轴向弯曲正应力。
- **挠度云图** 中，颜色表示向下的位移量，黑线标出最大下挠所在的截面。各工况的色标会自动缩放，比较时请看数值。
- 再次点击已开启的云图按钮或离开求解页，即可恢复原梁外观。修改参数或载荷后需要重新求解。

### 3. 比较截面，生成推荐梁

在 **尺寸推荐** 中双击单元格修改宽高，也可以添加或删除候选。默认的四组尺寸只是示例。点击 **计算推荐尺寸**，完成后进入 **结果展示** 查看对比。

| 截面（宽 × 高） | 最大节点挠度 | 与 0.600 mm 限值比较 | 结论 |
| --- | ---: | ---: | --- |
| 30 × 50 mm | 0.864 mm | 超出 0.264 mm | 原梁超限 |
| 30 × 55 mm | 0.649 mm | 超出 0.049 mm | 超限 |
| **30 × 60 mm** | **0.500 mm** | **剩余 0.100 mm** | **推荐** |
| 30 × 65 mm | 0.393 mm | 剩余 0.207 mm | 满足 |

为什么选 60 mm 高的梁？它和 65 mm 高的梁都满足限值，但截面积为 1800 mm²，比后者少 150 mm²。跨度和材料相同时，前者用料更少。

<details>
<summary>查看实际界面 · 原梁求解与推荐截面对比</summary>

| 求解计算 · 原梁 30 × 50 mm | 结果展示 · 推荐截面 30 × 60 mm |
| :---: | :---: |
| ![原梁最大节点挠度约 0.864 mm，超过限值](docs/images/beam-solver.png) | ![推荐梁节点挠度曲线，跨中下挠约 0.500 mm](docs/images/beam-results.png) |

</details>

回到 **尺寸推荐**，点击 **生成推荐梁模型**，几何树中会新增一个实体。原梁和推荐梁共用中心线，查看其中一根时，可在几何树中隐藏另一根。若要在报告中保留原梁云图，请保持原梁可见，并隐藏遮挡它的模型。

### 4. 导出报告

先完成 **计算推荐尺寸**，再打开 **报告导出**。只运行原梁的「开始求解」还不能导出截面对比报告。

- 需要三维云图时，选择 **用 OpenRadioss 求解并生成报告**。程序会按截面和工况重新求解并截取原梁云图。
- 只需要解析结果时，选择 **仅用解析解生成报告**。该报告不含三维云图。

在弹窗中选择保存位置，点击 **导出**。浏览器可直接打开 `.html` 文件，表格软件可打开同目录下的 `.csv` 文件。

> [!NOTE]
> 报告表格的作用位置固定写为跨中，按总载荷和截面高度区分结果。总载荷相同或截面同高不同宽时，导出可能提示结果重复。建议使用本例的跨中单堆、同宽不同高截面进行导出。其他工况请以界面中的实际输入和计算结果为准。

**适用范围**　当前模型采用两端简支、等截面实心矩形梁和竖向集中载荷。推荐依据为最大节点挠度。应力云图展示梁单元的弯曲正应力，不代表三维实体单元的 von Mises 等效应力。计算未包含自重、强度和稳定性校核，适用于教学与初步选型。

## 项目贡献者

<p align="center">
  <a href="https://github.com/victorical"><img src="docs/images/contributors/victorical.png" width="84" height="84" alt="victorical" title="victorical · 参数设置与原梁建模"></a>
  <a href="https://github.com/lzylzy2005"><img src="docs/images/contributors/lzylzy2005.png" width="84" height="84" alt="lzylzy2005" title="lzylzy2005 · 载荷设置与工况管理"></a>
  <a href="https://github.com/achiever-zbw"><img src="docs/images/contributors/achiever-zbw.png" width="84" height="84" alt="achiever-zbw" title="achiever-zbw · 求解器调度与应力云图"></a>
  <a href="https://github.com/git-user-do"><img src="docs/images/contributors/git-user-do.png" width="84" height="84" alt="git-user-do" title="git-user-do · 挠度云图与峰值标记"></a>
  <a href="https://github.com/ZYFLYT"><img src="docs/images/contributors/ZYFLYT.png" width="84" height="84" alt="ZYFLYT" title="ZYFLYT · 尺寸推荐与结果展示"></a>
  <a href="https://github.com/xiaojiayi1213"><img src="docs/images/contributors/xiaojiayi1213.png" width="84" height="84" alt="xiaojiayi1213" title="xiaojiayi1213 · 报告与云图导出"></a>
</p>


## 源码与许可

横梁设计功能位于 [OperatorsModel](FITK_Apps/APPGeomOCC/OperatorsModel)，报告模块位于 [GUIFrame](FITK_Apps/APPGeomOCC/GUIFrame)，计算测试位于 [Tests](FITK_Apps/APPGeomOCC/Tests)。其他应用、组件、接口与框架分别位于 [FITK_Apps](FITK_Apps)、[FITK_Component](FITK_Component)、[FITK_Interface](FITK_Interface) 和 [FITK_Kernel](FITK_Kernel)。

感谢 FastCAE 开源项目。上游介绍见 [README.upstream.md](README.upstream.md)，源码来源与版本见 [sources.json](sources.json)。请保留 [FastCAE 的 BSD 3-Clause 许可](License.txt) 及各组件随附的版权声明、许可文件与 NOTICE。

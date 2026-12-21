# FastCAE 源码仓库

本仓库汇集 FastCAE 的应用、组件、接口与核心框架。源码目录已经展开，直接克隆即可阅读，浏览各模块时无需跳转到其他 Git 仓库。

| 目录 | 主要内容 |
| --- | --- |
| [FITK_Apps](FITK_Apps) | APPGeomOCC 几何建模、APPFlow 流体、AppFlowPHengLEI 风雷、APPCFDPost 后处理和 APPRadioss 结构仿真 |
| [FITK_Component](FITK_Component) | 几何、网格、渲染、数据读写和求解器驱动等组件 |
| [FITK_Interface](FITK_Interface) | 几何、物理、网格、结构和后处理等模块的接口 |
| [FITK_Kernel](FITK_Kernel) | 应用框架、核心数据、适配器、参数和 Python 接口 |

应用目录保留各自的依赖源码版本。顶层模块和应用内的同名模块可能对应不同提交。原始仓库及版本记录在 [sources.json](sources.json)，其中 requested 是原始引用，revision 是本次取得的版本。APPFlow、APPGeomOCC 和 AppFlowPHengLEI 原指定的 Tools 提交无法取得，改用 0f315e7。清单包含 Tools 来源以便查找依赖。

本仓库只发布源代码、源码所需界面资源、配置与许可文件。编译器、Qt、第三方预编译依赖、求解器、运行目录、压缩包和课程报告均需另行准备。部分上游组件原本只提供接口头文件和预编译库，仓库保留可取得的头文件。请勿运行旧版子模块初始化命令。

原项目介绍见 [README.upstream.md](README.upstream.md)。请保留 [FastCAE 的 BSD 3-Clause 许可](License.txt) 及各组件随附的版权声明、许可文件与 NOTICE。

Windows 构建准备、兼容修改及横梁试算脚本见 [FastCAE-Windows](FastCAE-Windows/README.md)。

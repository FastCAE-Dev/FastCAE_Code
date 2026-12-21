# Windows 源码配置

本目录保留构建五个桌面程序所用的脚本、CMake 配置和 22 个有本地改动的文件。源代码本体位于上一级的 FITK_Apps、FITK_Component、FITK_Interface 和 FITK_Kernel。components.json 指明每个应用需要从顶层取用的组件，overrides 中的文件是最后应用的 Windows 修改。包括 C++17 和 VTK 适配、CFDPost 退出时的资源释放修复，以及按需打开 AI 助手等修改。

## 外部依赖

- 本机使用 Windows x64、Visual Studio 2022 Community、Qt 5.14.2 msvc2017_64、CMake、Ninja 和 Python 3.12。按本机路径调整 build.cmd、ph.cmd、ph.py、deploy.py 和启动脚本。风雷版另用 Qt Creator 自带的 jom。
- 从上一级 sources.json 所列的 Tools 来源取得对应的 Win64 依赖，解压到本目录 Tools/Win64。保留 Tools/cmake 中的配置，核对 OCC、VTK942、VTK、Python37、PythonQt、OpenGL、SogouWorkflow 和 OpenSSL-Win64 等目录。风雷版使用 VTK 9.0。预处理会从 OpenGL/glew/bin/Release/x64 补齐 Qt 资源。AI 资源使用空白配置占位。
- 部署脚本从 MSMPI/Extracted 读取 Microsoft MPI 的 msmpi64.dll、msmpires64.dll、MicrosoftMPI_Redistributable_EULA.rtf 与 MPI_Redistributables_TPN.txt。
- 结构版还需要从对应上游组件取得 FITKAbaqusData、FITKAbaqusIOINP、FITKAbaqusRadiossDataMapper、FITKNastranBDFIO 和 FITKInterfaceStructural 的 Release 库。将各自的 lib 目录放回 FITK_Apps/APPRadioss 对应组件下，再运行 prepare.py。为部署配套求解器，需另备仓库根目录下的 可执行程序/AppRadioss-v1.6.7z。独立 HTTP 服务端缺少 FITKServerFramework，桌面构建不包含该服务端。
- 各应用还需根据用途自行配置外部求解器。不得把密钥、.env、预编译库、安装包或本机运行结果提交到源码仓库。

## 示例

在本目录中打开 PowerShell，依次执行以下命令。每步成功后再进行下一步。

```powershell
python .\prepare.py APPGeomOCC
.\build.cmd APPGeomOCC 16
python .\deploy.py APPGeomOCC
& '.\启动\01 几何建模.cmd'
```

其他 CMake 目标为 APPFlow、APPCFDPost 和 APPRadioss。风雷版先运行 python .\prepare.py AppFlowPHengLEI，再运行 .\ph.cmd。检查 ph.log 中没有失败或未构建的目标，最后运行 python .\deploy.py AppFlowPHengLEI。

prepare.py 在当前目录下创建各应用独立的构建副本，遇到已有副本时停止以保护本地修改。继续开发时请将改动同步到版本管理下的原始源文件或 overrides，生成目录默认被 Git 忽略。启动脚本依赖部署后的 Run 目录。

Course/beam.geo 是横梁几何生成脚本，Course/beam_probe.py 是独立计算检查，使用 Python 3.12 x64 与 openseespywin 3.8.0.0。可执行 python -m pip install --target Course/solver openseespywin==3.8.0.0 后运行 python Course/beam_probe.py。此脚本尚未接入 FastCAE 菜单。

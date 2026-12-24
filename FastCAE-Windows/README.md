# Windows 安装与启动指南

[返回项目首页](../README.md) · [快速开始](../README.md#快速开始) · [横梁使用教程](../README.md#使用教程) · [常见问题](#常见问题)

横梁设计集成在 FastCAE 几何建模版 `APPGeomOCC` 中。**08** 负责同步本地源码、编译、部署和启动。**01** 直接打开上次部署的版本。两个脚本都不会下载第三方库或求解器。

以下命令在 **Windows x64 的 PowerShell** 中执行。先按[首页安装教程](../README.md#安装教程)用 Git 克隆项目，再进入仓库根目录，也就是能同时看到 `FITK_Apps` 和 `FastCAE-Windows` 的位置。建议使用较短的本地路径，例如 `D:\FastCAE_Code`。

## 1. 准备编译环境

| 工具 | 本机验证配置 | 需要核对的内容 |
| --- | --- | --- |
| Git for Windows | Git 2.49，Git LFS 3.6 | 08 需要 `git`。从上游获取大文件需要 Git LFS。 |
| Visual Studio 2022 | Community，MSVC x64 | 勾选「使用 C++ 的桌面开发」、Windows SDK 和 C++ CMake 工具。 |
| Qt | 5.14.2，`msvc2017_64` | 使用 MSVC 64 位套件，确认有 `bin\uic.exe` 和 `plugins\platforms\qwindows.dll`。 |
| CMake 与 Ninja | CMake 4.2，Visual Studio 附带的 Ninja | `cmake` 需能从 PowerShell 调用。Ninja 的目录由 `build.cmd` 加入 PATH。 |
| Python | Python 3.12 x64 | 用于运行构建脚本。程序内嵌的 Python 3.7 由 Win64 依赖包提供。 |

```powershell
git --version
git lfs version
python --version
cmake --version
```

如果安装位置不同，先核对下面三个文件。使用默认路径时无需修改。

| 文件 | 检查位置 |
| --- | --- |
| [build.cmd](build.cmd) | 开头的 `vcvars64.bat`、`QT` 和 `PATH`。保留原有的 `call` 与 `set "QT=..."` 写法，08 会读取这两行。 |
| [deploy.py](deploy.py) | 开头的 `qt = Path(...)` 与 `build.cmd` 指向同一个 Qt 套件，默认是 `C:/Qt/Qt5.14.2/5.14.2/msvc2017_64`。 |
| [08 横梁设计一键编译启动.cmd](启动/08%20横梁设计一键编译启动.cmd) | 优先使用 `D:\anaconda\python.exe`，该路径不存在时调用 PATH 中的 `python`。 |

## 2. 准备三个外部依赖

已从组员处取得完整依赖的同学，可直接按下图放置，再跳到[环境自检](#3-环境自检)。保留仓库自带的 `Tools\cmake`。解压后注意避免 `Win64\Win64`、`MSMPI\MSMPI` 或 `OpenRadioss\OpenRadioss` 多套一层。

```text
FastCAE-Windows/
├─ Tools/
│  ├─ cmake/                         仓库已有
│  └─ Win64/                         OCC、qwt、Python37、PythonQt 等
├─ MSMPI/
│  └─ Extracted/
│     ├─ msmpi64.dll
│     ├─ msmpires64.dll
│     ├─ MicrosoftMPI_Redistributable_EULA.rtf
│     └─ MPI_Redistributables_TPN.txt
└─ Run/
   └─ APPRadioss/bin/OpenRadioss/
      ├─ exec/
      │  ├─ starter_win64.exe
      │  ├─ engine_win64.exe
      │  └─ th_to_csv_win64.exe
      ├─ extlib/
      └─ hm_cfg_files/
```

### FastCAE Win64 依赖

从上游 [Tools 仓库](https://atomgit.com/fastcaecodebase/Tools) 取得 `Win64.zip`，解压到 `FastCAE-Windows\Tools`。本项目验证用的包来自提交 `b4219d9`，约 1.81 GB。这个包包含 `SogouWorkflow` 和 `OpenSSL-Win64`，当前构建的 HTTP 组件会用到它们。

<details>
<summary>用 Git LFS 获取 Win64.zip 并解压</summary>

以下命令在项目旁边建立独立的依赖目录，只取需要的压缩包。两个上游仓库都使用 Git LFS，下载到只有一百多字节的文件时，请先排查 LFS。

```powershell
git clone --no-checkout --filter=blob:none https://atomgit.com/fastcaecodebase/Tools.git ..\FastCAE-Tools
git -C ..\FastCAE-Tools lfs install --local
git -C ..\FastCAE-Tools checkout b4219d9 -- .gitattributes Win64.zip
$zip = '..\FastCAE-Tools\Win64.zip'
if ((Get-Item -LiteralPath $zip).Length -ne 1812723537) { throw '请检查 Win64.zip 是否下载完整' }
tar.exe -xf $zip -C '.\FastCAE-Windows\Tools'
```

[来源清单](../sources.json) 中 `APPGeomOCC/Tools` 的 `0f315e7` 记录的是最初整理源码时的版本。其 Win64 压缩包缺少上述两个目录。构建当前横梁版请使用本节给出的依赖版本。

</details>

### Microsoft MPI

[部署脚本](deploy.py) 会从 `FastCAE-Windows\MSMPI\Extracted` 复制上面列出的四个文件。即使系统已经安装了 MPI，也需要在这个目录放好文件。

如果拿到的 `MSMPI.zip` 内部已经有 `MSMPI\Extracted`，直接解压到 `FastCAE-Windows`。若没有现成压缩包，可从 [Microsoft MPI 10.1.3 下载页](https://www.microsoft.com/en-us/download/details.aspx?id=105289) 获取 `msmpisetup.exe`。

<details>
<summary>从 Microsoft 官方安装包提取四个文件</summary>

以下步骤使用 7-Zip 命令行，针对 Microsoft MPI 10.1.3 的 `msmpisetup.exe`。请将安装包保存在「下载」目录。如安装包或 7-Zip 在其他位置，请先修改前两行。提取前请阅读并遵守 Microsoft 的许可条款。

```powershell
$setup = Join-Path $HOME 'Downloads\msmpisetup.exe'
$sevenZip = 'C:\Program Files\7-Zip\7z.exe'
$mpi = '.\FastCAE-Windows\MSMPI'
& $sevenZip e '-t#' $setup '4.msi' "-o$mpi"
if ($LASTEXITCODE -ne 0) { throw '请核对安装包版本和 7-Zip 路径' }
& $sevenZip e "$mpi\4.msi" "-o$mpi\Extracted" msmpi64.dll msmpires64.dll MicrosoftMPI_Redistributable_EULA.rtf MPI_Redistributables_TPN.txt
```

提取后确认两个 DLL 的文件名都带有 `64`。不要把 32 位 DLL 改名后使用。

</details>

### OpenRadioss 求解器

从 [FastCAECodeBase 上游仓库](https://atomgit.com/fastcaecodebase/FastCAECodeBase) 的「可执行程序」目录取得 `AppRadioss-v1.6.7z`。把里面的 `AppRadioss\OpenRadioss` **整个文件夹**放到 `FastCAE-Windows\Run\APPRadioss\bin`。也可以从已配置的同版本环境复制该目录。

<details>
<summary>用 Git LFS 获取 AppRadioss 压缩包，只解压求解器</summary>

```powershell
git clone --no-checkout --filter=blob:none https://atomgit.com/fastcaecodebase/FastCAECodeBase.git ..\FastCAE-Upstream
git -C ..\FastCAE-Upstream lfs install --local
git -C ..\FastCAE-Upstream checkout 49de9af -- .gitattributes '可执行程序/AppRadioss-v1.6.7z'
$archive = '..\FastCAE-Upstream\可执行程序\AppRadioss-v1.6.7z'
if ((Get-Item -LiteralPath $archive).Length -ne 285373493) { throw '请检查 AppRadioss 压缩包是否下载完整' }
$bin = '.\FastCAE-Windows\Run\APPRadioss\bin'
New-Item -ItemType Directory -Force -Path $bin | Out-Null
tar.exe -xf $archive -C $bin --strip-components 1 'AppRadioss/OpenRadioss'
```

如果系统的 `tar.exe` 无法解压 7z 格式，可以用 7-Zip 手动提取。几何建模程序会按相对路径查找求解器，无需另行启动结构仿真窗口。

</details>

## 3. 环境自检

在仓库根目录执行以下命令。它会列出关键文件和目录中的缺失项，不会修改文件。

```powershell
$root = '.\FastCAE-Windows'
$required = @(
    'Tools\Win64\OCC\bin\TKOpenGl.dll'
    'Tools\Win64\qwt\bin\qwt.dll'
    'Tools\Win64\Python37\python37.dll'
    'Tools\Win64\PythonQt\bin\PythonQt-Qt5-Python3.7.dll'
    'Tools\Win64\OpenGL\glew\bin\Release\x64\glew32.dll'
    'Tools\Win64\SogouWorkflow\lib\workflow.lib'
    'Tools\Win64\OpenSSL-Win64\lib\VC\x64\MTd\libssl_static.lib'
    'MSMPI\Extracted\msmpi64.dll'
    'MSMPI\Extracted\msmpires64.dll'
    'MSMPI\Extracted\MicrosoftMPI_Redistributable_EULA.rtf'
    'MSMPI\Extracted\MPI_Redistributables_TPN.txt'
    'Run\APPRadioss\bin\OpenRadioss\exec\starter_win64.exe'
    'Run\APPRadioss\bin\OpenRadioss\exec\engine_win64.exe'
    'Run\APPRadioss\bin\OpenRadioss\exec\th_to_csv_win64.exe'
    'Run\APPRadioss\bin\OpenRadioss\extlib'
    'Run\APPRadioss\bin\OpenRadioss\hm_cfg_files'
)
$missing = $required | Where-Object { -not (Test-Path -LiteralPath (Join-Path $root $_)) }
if ($missing) { $missing | ForEach-Object { "缺少 $_" } } else { '关键依赖路径检查通过' }
```

## 4. 编译、部署与启动

首次运行或更新源码后，在仓库根目录执行下面的命令。08 会自动准备编译副本，通常无需手动运行 `prepare.py`。

```powershell
& '.\FastCAE-Windows\启动\08 横梁设计一键编译启动.cmd'
```

看到 **FastCAE-GeomOCC** 主窗口后，点击顶部 **横梁设计**，按照[默认算例](../README.md#快速开始)检查建模、求解与推荐。

| 使用场景 | 运行方式 |
| --- | --- |
| 编译、部署并打开程序 | [08 横梁设计一键编译启动.cmd](启动/08%20横梁设计一键编译启动.cmd) |
| 只检查能否编译 | 在 08 命令末尾加 `--build-only`，跳过部署和启动 |
| 更新运行目录，稍后再打开 | 在 08 命令末尾加 `--no-launch` |
| 直接打开已部署版本 | [01 几何建模.cmd](启动/01%20几何建模.cmd) |

**开发时请修改仓库里的源码。** [beam_dev.py](beam_dev.py) 读取 [components.json](components.json) 的 `APPGeomOCC` 清单，同步 [应用源码](../FITK_Apps/APPGeomOCC) 和其中列出的顶层组件。`FastCAE-Windows\APPGeomOCC` 是编译副本，`Run\APPGeomOCC\bin` 是部署目录，两处都不用于提交代码。08 不会自动执行 `git pull`。

## 常见问题

| 现象 | 建议操作 |
| --- | --- |
| 第一步找不到 `msmpi64.dll` | 检查 `MSMPI\Extracted` 层级和四个文件。安装系统 MPI 后仍需按上文准备此目录。 |
| CMake 找不到 `workflow.lib` 或 `libssl_static.lib` | 核对 Win64 压缩包版本，检查 `SogouWorkflow` 和 `OpenSSL-Win64`，保留仓库中的 CMake 配置。 |
| 已能建模，点击求解却找不到 `starter_win64.exe` | 08 只部署几何建模版。按上文补齐 `Run\APPRadioss\bin\OpenRadioss`，确认 `exec`、`extlib` 和 `hm_cfg_files` 同级。 |
| 更新源码后仍然看到旧界面 | 保存工程并关闭旧窗口，再运行 08。01 只会打开已部署的版本。 |
| 提示原梁尺寸已改变，或云图不可用 | 在参数页生成或更新原梁，确认几何树中原梁可见，再到求解页重新计算。求解时请选择预设材料。 |
| 结果展示为空，或报告无法导出 | 在 **尺寸推荐** 中至少保留一个候选，点击 **计算推荐尺寸**。修改输入后需要重新计算。 |
| 编译或部署失败 | 查看 `FastCAE-Windows\build\beam-dev\latest.log` 中第一条错误。若提示编译副本也被修改，请先比较并保留自己的改动。 |

## 其他应用与上游配置

<details>
<summary>查看其余桌面程序、兼容修改和独立试算脚本</summary>

[components.json](components.json) 记录各应用所需的顶层组件，[overrides](overrides) 保留 Windows 兼容修改，包括 C++17 和 VTK 适配、CFDPost 退出时的资源释放修复，以及按需打开 AI 助手。应用目录与顶层同名模块可能对应不同提交，原始来源见 [sources.json](../sources.json)。

其他 CMake 目标包括 `APPFlow`、`APPCFDPost` 和 `APPRadioss`。从仓库根目录进入 `FastCAE-Windows` 后，首次构建可按下面的示例分步执行。每步成功后再执行下一步。`prepare.py` 遇到已有副本时会停止，以保护本地修改。

```powershell
Set-Location .\FastCAE-Windows
python .\prepare.py APPFlow
.\build.cmd APPFlow 16
python .\deploy.py APPFlow
& '.\启动\04 流体 OpenFOAM.cmd'
```

- 风雷版使用 VTK 9.0 和 Qt Creator 附带的 jom。核对 `ph.cmd` 和 `ph.py` 后，运行 `python .\prepare.py AppFlowPHengLEI`、`.\ph.cmd`，检查 `ph.log`，最后运行 `python .\deploy.py AppFlowPHengLEI`。
- 编译完整结构仿真应用还需要 `FITKAbaqusData`、`FITKAbaqusIOINP`、`FITKAbaqusRadiossDataMapper`、`FITKNastranBDFIO` 和 `FITKInterfaceStructural` 的 Release 库。先把各自的 `lib` 目录放回 `FITK_Apps/APPRadioss` 对应组件下。该应用的 `deploy.py` 另从仓库根目录的 `可执行程序/AppRadioss-v1.6.7z` 提取求解器和 Gmsh。独立 HTTP 服务端缺少 `FITKServerFramework`，桌面构建不包含该服务端。
- [beam.geo](Course/beam.geo) 是独立几何脚本。[beam_probe.py](Course/beam_probe.py) 是使用 Python 3.12 x64 与 `openseespywin 3.8.0.0` 的独立试算脚本。可在本目录运行 `python -m pip install --target Course/solver openseespywin==3.8.0.0`，再执行 `python Course/beam_probe.py`。横梁设计面板直接使用 OpenRadioss，无需安装此试算依赖。

按各应用用途配置外部求解器。请勿把密钥、`.env`、预编译库、安装包或本机运行结果提交到源码仓库。

</details>

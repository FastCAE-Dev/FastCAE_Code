# FITKMeshIO

## 模块简介

FITKMeshIO 是 FITK 网格数据的 HDF5 读写组件。

该模块以 `IO::FITKMeshIOInterface` 为统一组件入口，对外承接结构化网格、非结构化网格以及组件列表的读写；对内通过 Reader / Writer 与多组 `FITKMeshIOAdaptor*` 适配器，把网格对象映射到 HDF5，或从 HDF5 恢复网格对象。

从当前接口和源码命名可以看出，模块覆盖的内容包括：

- 结构化网格
- 非结构化网格
- 节点与单元
- 集合与表面
- 组件列表
- 读写过程中的 ID 映射

因此，它在仓库中的定位是“网格持久化组件”。

## 架构与目录

从当前目录中的文件看，FITKMeshIO 可以按“组件入口、读写主流程、对象适配器、ID 映射与枚举、构建文件”几个类别理解。

```text
FITKMeshIO
├── 组件入口
│   └── FITKMeshIOInterface.h / .cpp
├── 读写主流程
│   ├── FITKMeshIOReader.h / .cpp
│   ├── FITKMeshIOWriter.h / .cpp
│   └── FITKMeshIOAdaptorBase.h / .cpp
├── 网格对象适配器
│   ├── FITKMeshIOAdaptorMeshStructured.h / .cpp
│   ├── FITKMeshIOAdaptorMeshUnstructured.h / .cpp
│   ├── FITKMeshIOAdaptorMeshUnstructuredNode.h / .cpp
│   ├── FITKMeshIOAdaptorMeshUnstructuredElement.h / .cpp
│   ├── FITKMeshIOAdaptorSet.h / .cpp
│   └── FITKMeshIOAdaptorSurface.h / .cpp
├── 辅助类型
│   ├── FITKMeshIOIDMap.h / .cpp
│   └── FITKMeshIOEnum.h
├── 构建文件
│   ├── CMakeLists.txt
│   ├── FITKMeshIO.pro
│   ├── HDF5Config.cmake
│   └── hdf5.pri
└── 文档
    └── README.md
```

这里重点体现了“入口协调、读写器执行、适配器分工、辅助映射”这几层结构。

## 依赖关系

### 编译依赖

根据当前构建配置，该模块当前显式依赖：

- Qt5::Core
- Qt5::Gui
- Qt5::Widgets
- HDF5::HDF5
- FITKCore
- FITKAppFramework
- FITKInterfaceMesh
- FITKInterfaceModel
- FITKInterfaceIO
- FITKAdaptor

### 模块层级关系

- FITKMeshIO 位于组件层，建立在网格接口层与 IO 接口层之上。
- `FITKMeshGenACIS` 等模块会产出本模块需要保存的网格对象。
- 图形适配模块会消费本模块读出的网格对象。
- 上层应用通过组件接口触发网格工程保存与读取。

## 主要类与功能说明

### `IO::FITKMeshIOInterface`

组件统一入口类，负责：

- 执行读取和写出 `exec(indexPort)`
- 切换线程模式 `setRunInThread(...)`
- 查询执行结果 `isSuccess()`
- 设置和获取文件名 `setFileName(...)` / `getFileName()`
- 设置和获取版本号 `setVersion(...)` / `getVersion()`
- 管理结构化网格列表
- 管理非结构化网格列表
- 管理组件列表
- 清理缓存数据 `clear*()`

接口注释中还给出了版本含义：

- `1.0` 系列：非结构化网格
- `2.0` 系列：结构化网格
- `3.0` 系列：全部网格

### `FITKMeshIOReader` / `FITKMeshIOWriter`

分别负责网格 HDF5 读取与写出。

### `FITKMeshIOAdaptorBase`

网格 IO 适配器基类，是具体网格对象映射逻辑的共同基础。

### 主题适配器

- `FITKMeshIOAdaptorMeshStructured`：结构化网格
- `FITKMeshIOAdaptorMeshUnstructured`：非结构化网格整体
- `FITKMeshIOAdaptorMeshUnstructuredNode`：非结构化节点
- `FITKMeshIOAdaptorMeshUnstructuredElement`：非结构化单元
- `FITKMeshIOAdaptorSet`：集合
- `FITKMeshIOAdaptorSurface`：表面

### `FITKMeshIOIDMap`

用于维护读写过程中的 ID 映射关系。

## 在仓库中的实际用法

当前模块的典型使用场景包括：

### 1. 保存网格工程数据

把结构化网格、非结构化网格和组件列表统一写入 HDF5。

### 2. 打开网格工程数据

从 HDF5 中恢复网格对象列表，供后续显示、分析或再次保存。

### 3. 作为网格生成结果的持久化出口

网格生成模块完成离散化后，通常会由本模块负责保存结果。

## 构建与集成

### CMake

当前模块通过 CMake 构建为共享库：

- `project(FITKMeshIO VERSION 1.0.0 LANGUAGES CXX)`
- `add_library(${PROJECT_NAME} SHARED)`
- 启用 `AUTOMOC`、`AUTOUIC`、`AUTORCC`
- 通过 `TOOLS_DIR` 引入 HDF5 配置
- 通过 `link_fitk_library(...)` 链接 FITK 内部模块

### qmake

当前目录中同时保留了 `FITKMeshIO.pro` 与若干 HDF5 辅助工程文件。

### 在上层工程中的参与方式

FITKMeshIO 一般由上层应用在保存网格、打开网格或工程序列化时调用。

## 使用方法

典型接入流程如下：

1. 创建 `IO::FITKMeshIOInterface` 组件对象。
2. 通过 `setFileName(...)` 设置目标 HDF5 文件。
3. 根据读写需求设置 `setVersion(...)`、结构化网格列表、非结构化网格列表和组件列表。
4. 根据执行方式决定是否调用 `setRunInThread(false)` 关闭默认线程模式。
5. 通过 `exec(1)` 或 `exec(2)` 执行读取或写出。
6. 若采用同步方式，可直接检查 `isSuccess()` 和结果列表；若采用默认线程方式，应在完成信号后再读取结果。

需要注意的是，当前实现中 `m_runInThread` 默认为 `true`。因此如果不显式关闭线程模式，`exec(...)` 更接近“提交任务”，而不是同步返回最终读写结果。

## 使用示例

```cpp
#include "FITKMeshIOInterface.h"

IO::FITKMeshIOInterface io(nullptr);
io.setFileName("mesh.h5");
io.setVersion(3.0);
io.setStructuredMeshList(structuredList);
io.setUnstructuredMeshList(unstructuredList);
io.setComponentList(componentList);
io.setRunInThread(false);
bool ok = io.exec(2);   // 2: 写出
```

```cpp
IO::FITKMeshIOInterface io(nullptr);
io.setFileName("mesh.h5");
io.setRunInThread(false);
bool ok = io.exec(1);   // 1: 读取

if (ok && io.isSuccess())
{
    auto &structured = io.getStructuredMeshList();
    auto &unstructured = io.getUnstructuredMeshList();
    auto &components = io.getComponentList();
    Q_UNUSED(structured)
    Q_UNUSED(unstructured)
    Q_UNUSED(components)
}
```

## 使用建议

- 导出前先设置正确的版本号。
- 新增网格子对象时，优先新增一个对应的 `FITKMeshIOAdaptor*`。
- ID 映射逻辑应尽量集中维护，不要散落在各处。
- 修改格式版本时，应同时验证 Reader 与 Writer。
- 若采用线程模式，建议连接 `ioThreadFinishedSig()` 后再读取结果数据。

## 注意事项

- 该模块负责“网格持久化”，不负责网格生成算法。
- 默认线程模式下不要在任务结束前直接读取结果列表，也不要把 `exec(...)` 的即时返回值当成最终读写结果。
- 结构化网格和非结构化网格的适配逻辑应保持分层清晰。

## 补充说明

- 本模块 README 以当前仓库源码为准。
- 若接口头文件与 README 不一致，应优先修正 README。
- 若新增公开类型，应同步更新“主要类与功能说明”章节。
- 若新增依赖，应同步更新“依赖关系”章节。
- 若新增执行链节点，应同步更新“在仓库中的实际用法”章节。
- 若模块目录结构发生明显变化，应同步更新“架构与目录”章节。

## 维护建议

- 文档应优先描述模块边界，而不是展开业务层细节。
- 文档中的类名、函数名和模块名应与源码保持一致。
- 对于跨模块协作关系，应尽量写清“谁提供对象、谁消费对象、谁负责持久化或显示”。
- 对于组件入口类，应明确它只是组件统一入口，还是实际逻辑执行主体。
- 对于存在多套构建方式的模块，应保留 CMake 与 qmake 的说明。
- 对于依赖外部库的模块，应优先说明依赖边界，而不是讨论部署细节。

## 文档边界

- 本 README 主要用于帮助理解模块职责、结构与集成方式。
- 更细粒度的参数、返回值与异常语义，应以头文件和源码实现为准。
- 更具体的业务流程，应结合调用方代码一起阅读。
- README 不替代测试样例、构建脚本和接口注释。

最后更新时间：2026-04-23

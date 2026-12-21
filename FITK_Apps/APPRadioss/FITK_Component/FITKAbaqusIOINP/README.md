# FITKAbaqusIOINP - Abaqus INP文件读写组件

## 简介

FITKAbaqusIOINP 是 FITK_Component 组件层中专门负责 Abaqus INP 文件读写的模块，提供了面向 Abaqus 有限元分析模型的 INP 格式数据导入导出能力。该模块基于 FITKAdaptor 适配器层构建，支持从 INP 文件读取模型数据以及将模型数据写出为 INP 文件。

FITKAbaqusIOINP 的核心价值在于"实现 Abaqus INP 文件与内部数据结构的双向转换"。INP 文件是 Abaqus 软件的标准输入文件格式，通过本模块可以实现与 Abaqus 软件的数据交换，支持模型的导入导出。

## 模块定位

FITKAbaqusIOINP 位于 `FITK_Component` 下，属于 Abaqus 领域专用的 INP IO 组件模块，主要承担以下职责：

- 定义 INP 文件读写的主接口类（`FITKAbaqusINPIO`）。
- 提供 INP 文件的读取器（`FITKAbaqusINPReader`）和写出器（`FITKAbaqusINPWriter`）。
- 实现各类 Abaqus 业务数据的 INP 读写适配器，包括材料、截面、边界条件、载荷、约束、步骤、输出等。
- 定义 INP 文件解析和生成的关键字映射规则。

从架构层级来看，FITKAbaqusIOINP 位于 FITKAdaptor 适配器层之上，是 Abaqus 领域对 INP 文件格式的具体实现。

## 架构与目录

```text
FITKAbaqusIOINP
├── IO接口
│   ├── FITKAbaqusINPIO
│   ├── FITKAbaqusINPReader
│   └── FITKAbaqusINPWriter
├── 适配器基类
│   └── FITKAbaqusAbstractAdaptor
├── 材料适配器
│   ├── FITKAbaqusAdaptorMaterial
│   ├── FITKAbaqusAdaptorMaterialElastic
│   ├── FITKAbaqusAdaptorMaterialPlastic
│   ├── FITKAbaqusAdaptorMaterialDensity
│   ├── FITKAbaqusAdaptorMaterialDamping
│   └── FITKAbaqusAdaptorMaterialExpansion
├── 截面与装配适配器
│   ├── FITKAbaqusAdaptorSection
│   ├── FITKAbaqusAdaptorAssembly
│   └── FITKAbaqusAdaptorSet
├── 边界与载荷适配器
│   ├── FITKAbaqusAdaptorBoundary
│   ├── FITKAbaqusAdaptorLoad
│   ├── FITKAbaqusAdaptorPredefinedField
│   └── FITKAbaqusAdaptorAmplitude
├── 约束与连接适配器
│   ├── FITKAbaqusAdaptorConstraint
│   ├── FITKAbaqusAdaptorSpringDashpot
│   ├── FITKAbaqusAdaptorConnectorSection
│   └── FITKAbaqusAdaptorTransform
├── 步骤与输出适配器
│   ├── FITKAbaqusAdaptorStep
│   ├── FITKAbaqusAdaptorStepStatic
│   ├── FITKAbaqusAdaptorStepDynamic
│   ├── FITKAbaqusAdaptorStepFrequency
│   ├── FITKAbaqusAdaptorOutput
│   └── FITKAbaqusAdaptorOutputField
└── 关键字解析工具
    ├── InpKeyWordsChecker
    ├── InpKeyLineSpliter
    ├── InpReadInformationMapper
    └── InpWriteInformationMapper
```

## 依赖关系

### 编译依赖

- Qt5::Core
- FITKCore（FITKAbstractDataObject、FITKAbstractIOAdaptor）
- FITKAdaptor（FITKIOAdaptorFactory）

### 模块层级关系

- FITKAbaqusIOINP 直接依赖 `FITKCore` 和 `FITKAdaptor`，是适配器层 INP 能力在 Abaqus 领域的具体实现。
- AbaqusData 模块依赖本模块实现 INP 文件的导入导出。
- 本模块定义的关键字映射规则被多个适配器共享使用。

## 主要类与功能说明

### IO接口类

#### `FITKAbaqusINPIO`

Abaqus INP 文件读写的主接口类，继承自 `QObject` 和 `FITKComponentInterface`。该类是组件与应用程序框架交互的统一入口。

主要功能包括：

- 文件名设置：通过 `setFileName()` 方法设置要读写的 INP 文件路径。
- 读取等级设置：通过 `setReadLevel()` 方法设置读取等级（仅部件、部件和装配、全部）。
- 数据对象设置：通过 `setDataObject()` 方法设置当前操作的 Abaqus 数据对象。
- 执行读写：通过 `exec()` 方法根据端口参数（1：读取，2：写出）执行相应的 IO 操作。

#### `FITKAbaqusINPReader`

INP 文件读取器，负责解析 INP 文件内容并填充到数据对象中。读取器支持多种读取等级，可根据需要选择性读取部件、装配或全部模型数据。

#### `FITKAbaqusINPWriter`

INP 文件写出器，负责将数据对象序列化为 INP 文件格式。

### 适配器基类

#### `FITKAbaqusAbstractAdaptor`

所有 Abaqus INP 适配器的抽象基类，继承自 `FITKAbstractIOAdaptor`。该类为具体适配器提供通用的读写框架。

### 材料适配器

#### `FITKAbaqusAdaptorMaterial`

材料定义的 INP 读写适配器，负责读写材料定义块（`*MATERIAL`）。

#### `FITKAbaqusAdaptorMaterialElastic`

材料弹性属性的 INP 读写适配器，负责读写弹性属性（`*ELASTIC`）。

#### `FITKAbaqusAdaptorMaterialPlastic`

材料塑性属性的 INP 读写适配器，负责读写塑性属性（`*PLASTIC`）。

### 截面与装配适配器

#### `FITKAbaqusAdaptorSection`

截面属性的 INP 读写适配器，负责读写截面定义（`*SECTION`）和截面分配。

#### `FITKAbaqusAdaptorAssembly`

装配的 INP 读写适配器，负责读写装配定义（`*ASSEMBLY`）和实例信息。

### 边界与载荷适配器

#### `FITKAbaqusAdaptorBoundary`

边界条件的 INP 读写适配器，负责读写位移约束（`*BOUNDARY`）。

#### `FITKAbaqusAdaptorLoad`

载荷的 INP 读写适配器，负责读写各类载荷（`*CLOAD`、`*DLOAD`、`*CLOAD` 等）。

### 约束与连接适配器

#### `FITKAbaqusAdaptorConstraint`

约束的 INP 读写适配器，负责读写各类约束（`*TIE`、`*COUPLING`、`*MPC` 等）。

### 步骤与输出适配器

#### `FITKAbaqusAdaptorStep`

分析步骤的 INP 读写适配器，负责读写步骤定义（`*STEP`、`*STATIC`、`*DYNAMIC` 等）。

#### `FITKAbaqusAdaptorOutput`

输出请求的 INP 读写适配器，负责读写输出请求（`*OUTPUT`、`*NODE OUTPUT`、`*ELEMENT OUTPUT` 等）。

## 构建与集成

### CMake

当前模块通过 CMake 构建为共享库：

- `project(FITKAbaqusIOINP LANGUAGES CXX)`
- `add_library(${PROJECT_NAME} SHARED)`
- 启用 `AUTOMOC`
- 通过 `link_fitk_library(${PROJECT_NAME} FITKCore)` 链接底层模块
- 通过 `link_fitk_library(${PROJECT_NAME} FITKAdaptor)` 链接适配器层模块

### 在上层工程中的参与方式

FITKAbaqusIOINP 作为 Abaqus 领域专用的 IO 组件，一般由 AbaqusData 模块或应用程序框架进行链接和调用。典型的接入方式是在应用程序启动时注册组件接口，然后在数据导入导出时通过组件接口执行 INP IO 操作。

## 使用示例

### 1. 通过组件接口导入INP文件

```cpp
#include "FITKAbaqusIOINPInterface.h"

// 获取Abaqus INP IO接口
IO::FITKAbaqusINPIO* inpIO = 
    components->getComponentTByName<IO::FITKAbaqusINPIO*>("AbaqusINPIO");

// 设置文件名和数据对象
inpIO->setFileName("model.inp");
inpIO->setDataObject(abaqusData);

// 设置读取等级
inpIO->setReadLevel(IO::ReadALL);

// 设置是否在独立线程运行
// true: 投递到线程池执行，适合界面交互场景
inpIO->setRunInThread(true);

// 执行读取
if (inpIO->exec(1))  // 1表示读取操作
{
    qDebug() << "INP文件导入成功";
}
```

### 2. 通过组件接口导出INP文件

```cpp
#include "FITKAbaqusIOINPInterface.h"

// 获取Abaqus INP IO接口
IO::FITKAbaqusINPIO* inpIO = 
    components->getComponentTByName<IO::FITKAbaqusINPIO*>("AbaqusINPIO");

// 设置文件名和数据对象
inpIO->setFileName("exported_model.inp");
inpIO->setDataObject(abaqusData);

// false: 当前线程同步执行，exec 返回时读写已完成
inpIO->setRunInThread(false);

// 执行写出
if (inpIO->exec(2))  // 2表示写出操作
{
    qDebug() << "INP文件导出成功";
}
```

### 3. 分级读取INP文件

```cpp
// 设置数据对象
inpIO->setDataObject(abaqusData);

// 按需选择线程模式
inpIO->setRunInThread(true);

// 仅读取部件
inpIO->setReadLevel(IO::ReadPart);
inpIO->setFileName("parts_only.inp");
inpIO->exec(1);

// 读取部件和装配
inpIO->setReadLevel(IO::ReadAssembly);
inpIO->setFileName("parts_assembly.inp");
inpIO->exec(1);

// 读取全部模型
inpIO->setReadLevel(IO::ReadALL);
inpIO->setFileName("full_model.inp");
inpIO->exec(1);
```

## 使用建议

- 优先使用组件接口（`FITKAbaqusINPIO`）进行 INP 文件的导入导出。
- 根据需要选择合适的读取等级，避免不必要的解析开销。
- INP 文件的关键字定义遵循 Abaqus 标准，适配器实现应符合规范。
- 在进行数据交换时，注意 Abaqus 版本差异可能导致的关键字差异。

## 注意事项

- INP 文件的读取和写出需要正确的文件路径。
- 适配器的 `setDataObject()` 方法需要在 `exec()` 调用前执行。
- 可通过 `setRunInThread(true/false)` 控制是否在线程池中执行；默认是独立线程执行。
- 本模块专注于 INP 文件格式，不涉及 HDF5 文件格式。
- 关键字解析使用 `InpKeyWordsChecker` 进行校验，确保符合 Abaqus 规范。

最后更新时间：2026-04-25

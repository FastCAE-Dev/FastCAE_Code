# FITKCGNSIO

## 项目描述

FITKCGNSIO 是 FITK 框架的 CGNS（CFD General Notation System）文件输入输出组件。该组件提供了完整的 CGNS 文件读写功能，支持 CFD 计算流体力学数据的存储和交换。

## 主要功能

- **CGNS 文件读取**：支持读取 CGNS 格式的网格和场数据
- **CGNS 文件写入**：支持将网格和场数据写入 CGNS 格式
- **网格数据处理**：提供网格数据到 CGNS 数据格式的转换处理
- **抽象接口**：提供统一的 CGNS 读写抽象接口

## 技术栈

- **编程语言**：C++
- **框架**：Qt
- **依赖库**：CGNS 库
- **构建系统**：qmake

## 项目结构

```
FITKCGNSIO/
├── FITKAbstractCGNSReader.cpp/.h    # CGNS 读取器抽象基类
├── FITKAbstractCGNSWriter.cpp/.h    # CGNS 写入器抽象基类
├── FITKCGNSIOInterface.cpp/.h       # CGNS IO 接口类
├── FITKCGNSReader.cpp/.h           # CGNS 文件读取器
├── FITKCGNSWriter.cpp/.h           # CGNS 文件写入器
├── FITKMeshDataProcessToCGNSData.cpp/.h  # 网格数据处理到 CGNS 数据
├── FITKCGNSIOAPI.h                 # API 导出宏定义
├── FITKCGNSIO.pri                  # qmake 项目文件
├── FITKCGNSIO.pro                  # 主项目文件
└── cgns.pri                       # CGNS 库配置文件
```

## 核心类

### FITKCGNSIOInterface
CGNS IO 的主要接口类，提供统一的读写操作接口。

### FITKCGNSReader
负责读取 CGNS 文件，解析网格和场数据。

### FITKCGNSWriter
负责将数据写入 CGNS 文件，支持多种数据格式。

### FITKMeshDataProcessToCGNSData
处理网格数据到 CGNS 数据格式的转换。

## 依赖关系

- **FITK_Kernel**：依赖 FITK 核心模块
  - FITKCore
  - FITKAppFramework
- **外部库**：CGNS 库

## 编译要求

- Qt 5.x 或更高版本
- CGNS 库
- C++11 或更高标准
- 支持 CMake 或 qmake 构建系统

## 使用示例

```cpp
#include "FITKCGNSIOInterface.h"

// 创建 CGNS IO 接口
Interface::FITKCGNSIOInterface* cgnsIO = new Interface::FITKCGNSIOInterface();

// 读取 CGNS 文件
bool success = cgnsIO->readCGNSFile("mesh.cgns");

// 写入 CGNS 文件
success = cgnsIO->writeCGNSFile("output.cgns", meshData);
```

## 特性

- 支持结构化和非结构化网格
- 支持多块网格数据
- 支持流场数据存储
- 提供错误处理和状态报告
- 支持并行 IO 操作


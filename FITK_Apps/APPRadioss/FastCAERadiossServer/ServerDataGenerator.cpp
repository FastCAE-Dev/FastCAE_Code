/*
Copyright (c) 2020-2026, Qingdao Digital Intelligent Ship & Ocean Technology Co., Ltd.
All rights reserved.

This file is part of FastCAE and is distributed under the terms of the
BSD 3-Clause License. See the LICENSE file in the project root for details.
*/

/**
 * @file ServerDataGenerator.cpp
 * @brief 服务器数据生成器具体实现类定义
 * @author liobaojunAI
 * @date 2026-03-18
 */
#include "ServerDataGenerator.h"
#include "UserData.h"

ServerDataGenerator::ServerDataGenerator(AppFrame::FITKServerFramework* framework)
    : AppFrame::FITKAbstractServerDataGenerator(framework)
{
}

ServerDataGenerator::~ServerDataGenerator() = default;

AppFrame::FITKAbstractUserData* ServerDataGenerator::generateUserData()
{
    return new UserData();
}

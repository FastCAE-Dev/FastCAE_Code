/*
Copyright (c) 2020-2026, Qingdao Digital Intelligent Ship & Ocean Technology Co., Ltd.
All rights reserved.

This file is part of FastCAE and is distributed under the terms of the
BSD 3-Clause License. See the LICENSE file in the project root for details.
*/

/**
 * @file ServerDataGenerator.h
 * @brief 服务器数据生成器具体实现类声明
 * @details 继承 AppFrame::FITKAbstractServerDataGenerator，用于生成服务端用户数据对象
 * @author liobaojunAI
 * @date 2026-03-18
 */
#ifndef _SERVERDATAGENERATOR_H_
#define _SERVERDATAGENERATOR_H_

#include "FITK_Kernel/FITKServerFramework/FITKAbstractServerDataGenerator.h"

/**
 * @brief 服务器数据生成器具体实现类
 * @details 负责构建并返回 UserData 对象
 * @author liobaojunAI
 * @date 2026-03-18
 */
class ServerDataGenerator : public AppFrame::FITKAbstractServerDataGenerator
{
public:
    /**
     * @brief 构造函数
     * @param[in] framework 服务器框架对象指针
     */
    explicit ServerDataGenerator(AppFrame::FITKServerFramework* framework);
    /**
     * @brief 析构函数
     */
    virtual ~ServerDataGenerator() override;

    /**
     * @brief 生成用户数据对象
     * @return 用户数据对象指针
     */
    virtual AppFrame::FITKAbstractUserData* generateUserData() override;
};

#endif

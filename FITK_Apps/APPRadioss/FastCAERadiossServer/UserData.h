/*
Copyright (c) 2020-2026, Qingdao Digital Intelligent Ship & Ocean Technology Co., Ltd.
All rights reserved.

This file is part of FastCAE and is distributed under the terms of the
BSD 3-Clause License. See the LICENSE file in the project root for details.
*/

/**
 * @file UserData.h
 * @brief 用户数据具体实现类声明
 * @details 继承 AppFrame::FITKAbstractUserData，作为服务端用户数据对象的默认实现
 * @author liobaojunAI
 * @date 2026-03-18
 */
#ifndef _USERDATA_H_
#define _USERDATA_H_

#include "FITK_Kernel/FITKServerFramework/FITKAbstractUserData.h"

/**
 * @brief 用户数据具体实现类
 * @details 当前提供基础实现，可按业务需要继续扩展成员与行为
 * @author liobaojunAI
 * @date 2026-03-18
 */
class UserData : public AppFrame::FITKAbstractUserData
{
    Q_OBJECT
public:
    /**
     * @brief 构造函数
     */
    explicit UserData();
    /**
     * @brief 析构函数
     */
    virtual ~UserData() override;
};

#endif

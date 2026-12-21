/*
Copyright (c) 2020-2026, Qingdao Digital Intelligent Ship & Ocean Technology Co., Ltd.
All rights reserved.

This file is part of FastCAE and is distributed under the terms of the
BSD 3-Clause License. See the LICENSE file in the project root for details.
*/

/**
 * @file UserWorkspace.h
 * @brief 用户工作空间具体实现类声明
 * @details 继承 AppFrame::FITKAbstractUserWorkSpace，作为服务端用户工作空间对象的默认实现
 * @author libaojunAI
 * @date 2026-03-18
 */
#ifndef _USERWORKSPACE_H_
#define _USERWORKSPACE_H_

#include "FITK_Kernel/FITKServerFramework/FITKAbstractUserWorkSpace.h"

/**
 * @brief 用户工作空间具体实现类
 * @details 当前提供基础实现，可按业务需求继续扩展
 * @author libaojunAI
 * @date 2026-03-18
 */
class UserWorkspace : public AppFrame::FITKAbstractUserWorkSpaceManager
{

public:
    /**
     * @brief 构造函数
     */
    explicit UserWorkspace();
    /**
     * @brief 虚析构函数
     */
    virtual ~UserWorkspace() override;
};

#endif

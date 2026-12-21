/*
Copyright (c) 2020-2026, Qingdao Digital Intelligent Ship & Ocean Technology Co., Ltd.
All rights reserved.

This file is part of FastCAE and is distributed under the terms of the
BSD 3-Clause License. See the LICENSE file in the project root for details.
*/

#ifndef TASK_HANDLER_H
#define TASK_HANDLER_H

#include "FITK_Kernel/FITKServerFramework/FITKAbstractTaskHandler.h"
#include "FITK_Kernel/FITKServerFramework/FITKTaskHandlerFactory.h"

class TaskHandler : public AppFrame::FITKAbstractTaskHandler
{
public:
    explicit TaskHandler(AppFrame::FITKServerFramework* server);
    virtual ~TaskHandler() = default;

    void handleTask(AppFrame::FITKRequestAdapter* request, AppFrame::FITKResponseAdapter* response) override;
 
};

Register2FITKTaskHandlerFactory(/login, TaskHandler);

#endif // TASK_HANDLER_H
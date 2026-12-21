/*
Copyright (c) 2020-2026, Qingdao Digital Intelligent Ship & Ocean Technology Co., Ltd.
All rights reserved.

This file is part of FastCAE and is distributed under the terms of the
BSD 3-Clause License. See the LICENSE file in the project root for details.
*/

#include "FITK_Kernel/FITKServerFramework/FITKServerFramework.h"
#include "TaskHandler.h"
#include "ServerDataGenerator.h"
#include <iostream>

int main(int argc, char *argv[])
{

    AppFrame::FITKServerFramework server(argc,argv);
    server.registerServerDataGenerator(new ServerDataGenerator(&server));
    server.setAutoRemoveTime(60.0, 30.0);
  //  server.registerTaskHandler(new TaskHandler(&server));
    server.start();
    return 0;
}
 
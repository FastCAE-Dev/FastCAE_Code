/*
Copyright (c) 2020-2026, Qingdao Digital Intelligent Ship & Ocean Technology Co., Ltd.
All rights reserved.

This file is part of FastCAE and is distributed under the terms of the
BSD 3-Clause License. See the LICENSE file in the project root for details.
*/

#include "TaskHandler.h"
#include "FITK_Kernel/FITKServerFramework/FITKRequestAdapter.h"
#include "FITK_Kernel/FITKServerFramework/FITKResponseAdapter.h"
#include "FITK_Kernel/FITKServerFramework/FITKServerFramework.h"
#include "FITK_Kernel/FITKServerFramework/FITKServerData.h"
#include "FITK_Kernel/FITKServerFramework/FITKAbstractDataBaseConnector.h"
#include "FITK_Kernel/FITKServerFramework/FITKUserInfo.h" 
#include "UserData.h"
#include "UserWorkspace.h"
#include <iostream>
#include <sstream>
#include <string>

#include <WS2tcpip.h>

TaskHandler::TaskHandler(AppFrame::FITKServerFramework *server)
    : FITKAbstractTaskHandler(server)
{
}

void TaskHandler::handleTask(AppFrame::FITKRequestAdapter *request, AppFrame::FITKResponseAdapter *response)
{
    // 获取请求方法和URI
    std::string method = request->getMethod();
    std::string uri = request->getUri();

    // 获取请求体
    std::string body = request->getBody();     
    // 打印请求信息
    std::cout << "[FastCAERadiossServer] method=" << method
              << ", uri=" << uri
              << ", body_size=" << body.size();

    if (!body.empty())
    {
        std::cout << ", body_preview=" << body.substr(0, 120);
    }
    if (uri == "/login")
    {
        std::cout << "login request received";
        std::string username, password;
        username = request->getHeader("username");
        password = request->getHeader("password");
        
        AppFrame::FITKAbstractDataBaseConnector* dbConnector = FITKServerApp->getDatabaseConnector();
        if (dbConnector == nullptr || !dbConnector->isConnected())
        {
            body = "Database connection is not available.";
            response->setStatusCode("500"); 
            response->addHeader("Content-Type", "text/plain; charset=utf-8");
            response->setResponseText(body);
            return;
        }
        bool loginSuccess = dbConnector->executeQuery(QString("SELECT * FROM users WHERE username='%1' AND password='%2'").arg(QString::fromStdString(username)).arg(QString::fromStdString(password)));
        // 这里应该根据查询结果来判断登录是否成功，以下是示例逻辑，实际应用中需要根据数据库查询结果进行判断  
        if (loginSuccess)
        {
            body = "Login successful.";
        }
        else
        {
            body = "Login failed. Invalid username or password.";
            response->setStatusCode("401"); 
            response->addHeader("Content-Type", "text/plain; charset=utf-8");
            response->setResponseText(body);
            return;
        }

        UserWorkspace *workspace = new UserWorkspace();

        AppFrame::FITKServerData *serverData = FITKServerApp->getServerData();
        if (serverData)
        {
            UserData *userData = serverData->getUserData<UserData>();
            if (userData)
            {
                AppFrame::FITKAbstractUserWorkSpaceManager* manager =
                    userData->getWorkSpaceManager(QString::fromStdString(username));
                if (manager == nullptr)
                {
                    userData->insertWorkSpaceManager(AppFrame::FITKUserInfo(QString::fromStdString(username)), workspace);
                    workspace = nullptr;
                }
            }
        }

        if (workspace)
        {
            delete workspace;
            workspace = nullptr;
        }

        body = "Login successful, user workspace created.";
    }
     
    
    std::cout << std::endl;

    // 构建响应文本
    std::ostringstream replyBuilder;
    replyBuilder << "method=" << method << "\n"
                 << "body=" << body;
    const std::string replyText = replyBuilder.str();

    // 设置响应头，支持跨域访问
    response->addHeader("Access-Control-Allow-Origin", "*");
    response->addHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    response->addHeader("Access-Control-Allow-Headers", "Content-Type");

    if (method == "OPTIONS")
    {
        response->setStatusCode("204");
  //      response->setReasonPhrase("No Content");
        return;
    }

    // 设置响应状态码和内容
    response->setStatusCode("200");
  //  response->setReasonPhrase("OK");
    response->addHeader("Content-Type", "text/plain; charset=utf-8");
    response->setResponseText(replyText);
}

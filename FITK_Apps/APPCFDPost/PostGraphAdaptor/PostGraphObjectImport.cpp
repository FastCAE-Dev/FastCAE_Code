/*
Copyright (c) 2020-2026, Qingdao Digital Intelligent Ship & Ocean Technology Co., Ltd.
All rights reserved.

This file is part of FastCAE and is distributed under the terms of the
BSD 3-Clause License. See the LICENSE file in the project root for details.
*/

#include "PostGraphObjectImport.h"

#include <QDebug>

namespace Interface
{
    PostGraphObjectImport::PostGraphObjectImport(FITKAbstractCFDPostData* postData, Comp::FITKGraph3DWindowVTK* graph3DWidget) :
        PostGraphObjectBase(postData, graph3DWidget)
    {

    }

    PostGraphObjectImport::~PostGraphObjectImport()
    {
        
    }
}


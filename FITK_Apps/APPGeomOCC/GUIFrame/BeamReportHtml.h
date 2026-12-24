#pragma once

#include "GUIFrameAPI.h"

#include "BeamAnalysisData.h"

#include <QString>

namespace GUI
{
    /**
     * @brief  生成带三维云图的 HTML 分析报告。
     *         图片以 base64 内嵌，报告为单文件，可直接用浏览器或 Word 打开。
     * @param  data：一次分析的全部数据，其中 images 为云图文件路径
     * @param  path：HTML 保存路径
     * @param  error：失败原因
     * @return 成功返回 true
     */
    GUIFRAMEAPI bool beamWriteHtmlReport(const BeamAnalysisData &data, const QString &path, QString &error);
}

#include "string.h"
#include <string>
#include <iostream>
#include <fstream>
#include "../../include/plugin.h"
#include "../../include/plugin_error.h"
#include "../../include/string_utils.h"
extern "C" __declspec(dllexport) bool AVG32_match(std::string &fileName)
{
    if(string_utils::hasExtension(fileName, ".KOE") || string_utils::hasExtension(fileName, ".POT") || string_utils::hasExtension(fileName, ".CGM"))
    {
        return true;
    }
    else{ 
        return false;
    }
}
/* 封包资源提取函数 */
extern "C" __declspec(dllexport) int AVG32_KOE_extract_resource(std::string fileName,std::string outputDir)
{
    // std::cout << "此函数未实现 " << std::endl;
    // std::cout << "[AVG32] 保存资源到: " << fileName << std::endl;
    return PLUGIN_SUCCESS;
}

extern "C" __declspec(dllexport) int AVG32_KOE_extract_directory(std::string packageDir, std::string outputDir)
{
    // std::cout << "此函数未实现 " << std::endl;
    // std::cout << "[AVG32] 开始提取 KOE 目录: " << directory << std::endl;
    return PLUGIN_SUCCESS;
}
// KOE释放资源函数
extern "C" __declspec(dllexport) void AVG32_KOE_release(std::ifstream fin)
{
    std::cout << "[AVG32] 释放 KOE 资源" << std::endl;
}
extern "C" __declspec(dllexport) int AVG32_KOE_save_resource(const char *fileName)
{
    std::cout << "[AVG32] 保存资源到: " << fileName << std::endl;
    return PLUGIN_SUCCESS;
}
// KOE操作结构体
struct plugin_ext_operation AVG32_KOE_operation = {
    AVG32_match,                 /* match */
    AVG32_KOE_extract_directory,
    AVG32_KOE_extract_resource,
    NULL,
    NULL
    // AVG32_KOE_extract_directory, /* extract_directory */
    // AVG32_KOE_extract_resource,  /* extract_resource */
    // AVG32_KOE_save_resource,     /* save_resource */
    // AVG32_KOE_release            /* release */
};
extern "C" __declspec(dllexport) int register_plugin(struct plugin_register_callback *callback)
{
    if (!callback || !callback->add_extension)
    {
        return -1;
    }
    std::string pluginName = "AVG32";
    std::cout << "[AVG32] 注册插件..." << std::endl;
    if (callback->add_extension(callback->plugin,
                                ".KOE",
                                ".WAV", // 替换为 .WAV 音频文件
                                &AVG32_KOE_operation,
                                PLUGIN_EXT_FLAG_PKG | PLUGIN_EXT_FLAG_DIR,
                                pluginName))
    {
        return -1;
    }
    std::cout << "[AVG32] 插件注册完成" << std::endl;
    return 0;
}
// ==================== 插件信息获取函数 ====================
extern "C" __declspec(dllexport) void show_plugin_info(struct plugin_information *info)
{
    if (!info)
        return;

    struct plugin_information avg32_info = 
    {
        "Visual Art's",
        "AVG32/16M/TYPE_D",
        ".POT .CGM SEEN.TXT .KOE",
        "0.1.0",
        "小沙盒工作室",
        "2025.12.23",
        "AVG32 系统游戏资源提取插件"
    };

    // 将信息复制到传入的结构体
    *info = avg32_info;
}
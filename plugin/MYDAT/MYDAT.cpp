// 这个是我自己开发的封包格式
#include "../../include/rang_print.h"
#include <fstream>
#include <filesystem>
#include <iostream>
#include <string>
#include <string.h>
#include "../../include/plugin.h"
#include "../../include/plugin_error.h"
#include "../../include/mydat_package_format.h"
static bool MYDAT_pck_match(std::string& fileName)
{
    char magic[4];
    std::ifstream fin(fileName,std::ios::in | std::ios::binary);
    fin.read(magic,4);
    if(strcmp(magic,"PACK") == 0)
    {
        return true;
    }
    else{
        return false;
    }
}
// package_path:封包文件 output_dir:输出目录
static int MYDAT_pck_extract_resource(std::string packagePath,std::string outputDir)
{
    PackageFormat::Extractor extractor;
    if (!extractor.openPackage(packagePath)) 
    {
        std::cerr << "Error: " << extractor.getLastError() << std::endl;
        return PLUGIN_EOPEN;
    }
    
    if (!extractor.extractFile(packagePath,outputDir)) {
        std::cerr << "Error: " << extractor.getLastError() << std::endl;
        return  PLUGIN_EWRITE;
    }
    else{
        return PLUGIN_SUCCESS;   
    }
    
    extractor.close();
}
static int MYDAT_pck_extract_directory(std::string packageDir,std::string outputDir)
{
    PackageFormat::Extractor extractor;
    int result;
    if (!std::filesystem::exists(packageDir) || !std::filesystem::is_directory(packageDir))
    {
        std::string message = "目录不存在或不是有效目录: " + packageDir + "" + outputDir;
        rang_print(CMD_ERROR,message);
        // std::cerr << CMD_ERROR << "目录不存在或不是有效目录: " << pluginDir << CMD_RESET << endl;
        result = PLUGIN_EOPEN;
        return result;
    }
    else{
        if (!extractor.openPackage(packageDir))
        {
            std::cerr << "Error: " << extractor.getLastError() << std::endl;
            result = PLUGIN_EOPEN;
            return result;
        }

        if (!extractor.extractAll(outputDir))
        {
            std::cerr << "Error: " << extractor.getLastError() << std::endl;
            result  = PLUGIN_EWRITE;
            return result;
        }
    }
    return result;
    extractor.close();

}
/* 封包处理回调函数集合 */
static plugin_ext_operation MYDAT_pck_operation = {
	MYDAT_pck_match,				/* match */
	MYDAT_pck_extract_directory,							/* extract_directory */
	MYDAT_pck_extract_resource,		/* parse_resource_info */
	NULL,
	NULL
};
extern "C" __declspec(dllexport) int register_plugin(struct plugin_register_callback *callback)
{
    std::string pluginName = "MYDAT";
    if (!callback || !callback->add_extension)
    {
        return -1;
    }
    std::cout << "[MYDAT] 注册插件..." << std::endl;
    if (callback->add_extension(callback->plugin,
                                ".pck",NULL,&MYDAT_pck_operation,PLUGIN_EXT_FLAG_PKG | PLUGIN_EXT_FLAG_DIR,pluginName))
        return -1;
    std::cout << "[YU_RIS] 插件注册完成" << std::endl;
    return 0;
}

// ==================== 插件信息获取函数 ====================
extern "C" __declspec(dllexport) void show_plugin_info(struct plugin_information *info)
{
    if (!info)
        return;

    struct plugin_information MYDAT_info = 
    {
        "小沙盒工作室",				/* copyright */
	    "PCK简易封包格式",	/* system */
	    ".pck",		/* package */
	    "1.0.0",				/* revision */
	    "小沙盒工作室",				/* author */
	    "2025-12-12 18:59",		/* date */
		NULL
    };

    // 将信息复制到传入的结构体
    *info = MYDAT_info;
}
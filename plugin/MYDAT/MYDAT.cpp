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
    std::ifstream fin(fileName,std::ios::in | std::ios::binary);
    if (!fin.is_open())
    {
        std::cerr << "无法打开文件: " << fileName << std::endl;
        return false;
    }
    char magic[5] = {0}; // 多分配1个字节用于null终止符
    fin.read(magic,4);
      
    if (!fin) {
        std::cerr << "读取文件失败: " << fileName << std::endl;
        fin.close();
        return false;
    }
    bool result = (memcmp(magic, "PACK", 4) == 0);
    fin.close();
    std::cout << "MYDAT.cpp:29->[debug][MYDAT] 文件头: ";
    for (int i = 0; i < 4; i++) {
        std::cout << std::hex << (int)(unsigned char)magic[i] << " ";
    }
    std::cout << "匹配结果: " << result << std::endl;
    return result;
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
    
    if (!extractor.extractAll(outputDir)) {
        std::cerr << "Error: " << extractor.getLastError() << std::endl;
        extractor.close();
        return  PLUGIN_EWRITE;
    }
    else{
        extractor.close();
        return PLUGIN_SUCCESS;   
    }
}
// 本质上是在封包目录里对每一个封包文件进行解包
static int MYDAT_pck_extract_directory(std::string packageFile,std::string outputDir)
{
    PackageFormat::Extractor extractor;
    if (!std::filesystem::exists(packageFile) || !std::filesystem::is_regular_file(packageFile))
    {
        std::string message = ".pck路径不存在或不是有效.pck文件: " + packageFile + "" + outputDir;
        std::cerr << "Error: " << message << std::endl;
        // rang_print(CMD_ERROR,message);
        // std::cerr << CMD_ERROR << "目录不存在或不是有效目录: " << pluginDir << CMD_RESET << endl;
        return PLUGIN_EOPEN;
    }
    else{
        if (!extractor.openPackage(packageFile))
        {
            std::cerr << "Error: " << extractor.getLastError() << std::endl;
            return PLUGIN_EOPEN;
        }

        if (!extractor.extractAll(outputDir))
        {
            std::cerr << "Error: " << extractor.getLastError() << std::endl;
            return PLUGIN_EWRITE;
        }
    }
    extractor.close();
    return PLUGIN_SUCCESS;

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
		"插件名：MYDAT"
    };

    // 将信息复制到传入的结构体
    *info = MYDAT_info;
}
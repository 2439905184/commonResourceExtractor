#ifndef PLUGIN_H
#define PLUGIN_H
#include <string>
#include <Windows.h>
#include <map>
#include <vector>
// 标志位定义
#define PLUGIN_EXT_FLAG_PKG       0x00000001    /* 封包型 */
#define PLUGIN_EXT_FLAG_RES       0x00000002    /* 资源型 */
#define PLUGIN_EXT_FLAG_DIR       0x00020000    /* 含目录 */
#define PLUGIN_EXT_FLAG_RECURSION 0x00800000    /* 资源递归处理 */

#define FILE_MATCH_SUCCESS 0;  /* 文件数据结构匹配成功 */
#define FILE_MATCH_FAILED  -1;

/* 属性字段定义 */
#define PLUGIN_ATTRIBUTE_LEVEL_UNKNOWN	0x00000000	/* 未定义 */
#define PLUGIN_ATTRIBUTE_LEVEL_DEVELOP	0x00000001	/* 功能不完善，尚在开发中 */
#define PLUGIN_ATTRIBUTE_LEVEL_UNSTABLE	0x00000002	/* 功能虽然完善，但是不稳定 */
#define PLUGIN_ATTRIBUTE_LEVEL_STABLE		0x00000003	/* 功能完善且稳定 */
#define PLUGIN_ATTRIBUTE_SUPPORT64		0x40000000	/* 支持64位操作 */
#define PLUGIN_ATTRIBUTE_MT_SAFE			0x80000000	/* 多线程安全 */
#define PLUGIN_ATTRIBUTE_PRELOAD			0x01000000	/* 支持资源预读 */

struct plugin_information{
	const char *copyright;	/* 封包系统的版权描述信息 */
	const char *system;	/* 封包系统的描述信息 */
	const char *package;	/* 封包扩展名 */
	const char *revision;	/* 版本 */
	const char *author;	/* 作者 */
	const char *date;		/* 完成日期 */
	const char *notion;	/* 其他信息 */
};
struct plugin_ext_operation
{
	bool (*match)(std::string& fileName);  						                        /* 是否支持该封包 */
	int (*extract_directory)(std::string packageDir, std::string outputDir);                                      /* 提取directory数据 */
    int (*extract_resource)(std::string packageFile,std::string outputDir);           /* 提取资源文件数据 */
    int (*save_resource)(const char *fileName);                                     /* 保存资源数据 */
    void (*release)(std::ifstream fin);                                       /* 释放相关资源 */
};
struct plugin_register_callback
{
	struct plugin *plugin; 
	int (*add_extension)(struct plugin *plugin, 
                        const char *extension, 
                        const char *replace_extension,
                        struct plugin_ext_operation *operation, 
                        unsigned long flags,std::string& plugin_name);
};
// 扩展名信息结构
struct ExtensionInfo {
    std::string extension;
    std::string replace_extension;
    plugin_ext_operation* operation;
    unsigned long flags;
    HMODULE plugin_handle;
    std::string plugin_name;
};

class PluginManager
{
    public:
    // std::vector<ExtensionInfo> plugins;
    // 添加扩展名
    static int add_extension(struct plugin* plugin, 
                            const char* extension, 
                            const char* replace_extension,
                            struct plugin_ext_operation* operation, 
                            unsigned long flags,std::string& plugin_name);
    
    // 搜索并加载插件
    static bool search_plugins(std::string& fileName);
    // 提取单个封包文件
    static bool extract_file(std::string& packageFile, std::string& outputDir, ExtensionInfo& info);
    static bool extract_directory(std::string& packagePath, std::string& outputDir, ExtensionInfo& info);
    static ExtensionInfo* match_file(std::string& fileName);// 匹配单个封包文件
    static ExtensionInfo* match_file_in_dir(std::string &dirName); // 匹配多个封包文件
    // 卸载所有插件
    static void unload_all_plugins();
    static void load_all_plugins(bool verbose);
    std::vector<HMODULE> get_all_plugins_g_loaded_plugins();
    std::map<std::string, ExtensionInfo> get_all_plugins_g_extensions();
    void show_all_loaded_plugins();
    ExtensionInfo* get_extension_info(const std::string& extName);
};
// 主程序调用的函数声明
ExtensionInfo* match(std::string fileName);
ExtensionInfo* match_package_plugin(std::string fileName); // 重构后的函数 匹配单个封包文件对应的插件
ExtensionInfo* match_dir(std::string dirName);

bool search_plugins(std::string fileName);

// 插件必须导出的函数声明
typedef int (__cdecl *register_plugin_t)(struct plugin_register_callback *callback);
typedef void (__cdecl *show_plugin_info_t)(struct plugin_information *info);
#endif
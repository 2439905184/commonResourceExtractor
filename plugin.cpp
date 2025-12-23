#include <iostream>
#include <filesystem>
#include <Windows.h>
#include <string>
#include <vector>
#include "include/plugin.h"
class PluginManager
{
    public:
        std::vector<HMODULE> loaded_plugins;
        ~PluginManager();
};
PluginManager::~PluginManager()
{
    extern void unload_all_plugins();
    unload_all_plugins();
}
PluginManager pluginManager;

namespace fs = std::filesystem;

const char *pluginDir = "plugin";
bool search_plugins(std::string fileName)
{
    bool found_match = false;
    if (!fs::exists(pluginDir) || !fs::is_directory(pluginDir)) 
    {
        std::cerr << "目录不存在或不是有效目录: " << pluginDir << std::endl;
        return false;
    }
    for (const auto& entry : fs::directory_iterator(pluginDir)) 
    {
        if (entry.is_regular_file() && entry.path().extension() == ".dll") 
        {    
            std::string dllPath = entry.path().string();
            std::cout << "找到DLL文件: " << dllPath << std::endl;
            HMODULE plugin = LoadLibraryA(dllPath.c_str());
            pluginManager.loaded_plugins.push_back(plugin);
            if(plugin != NULL)
            {
                std::cout << "DLL加载插件成功: " << plugin << std::endl;
                FARPROC proc_match = GetProcAddress(plugin,"AVG32_match");
                FARPROC proc_extract = GetProcAddress(plugin,"AVG32_KOE_extract_resource");
                if(proc_match != NULL && proc_extract != NULL)
                {
                    typedef bool (*MatchFunction)(std::string);
                    MatchFunction avg32_match = (MatchFunction)proc_match;
                    typedef int (*ExtractFunction)(std::string);
                    ExtractFunction avg32_extract = (ExtractFunction)proc_extract;
                    if(avg32_match(fileName))
                    {
                        std::cout << "文件格式与匹配插件成功: " << plugin << std::endl;
                        std::cout << "开始提取文件" << std::endl;
                        avg32_extract(fileName);
                        found_match = true;
                    }
                    else{
                        std::cerr << "该文件扩展名:" + fileName + "不能在任何插件中找到注册的匹配项" << std::endl;
                    }
                }
                else{
                    std::cerr << "未找到插件匹配函数: " << "AVG32_match" << std::endl;
                    std::cerr << "未找到插件提取函数: " << "AVG32_KOE_extract_resource" << std::endl;
                }
            }
            else{
                std::cerr << "DLL加载插件失败: " << GetLastError() << std::endl;
            }
        }
    }
    return found_match;
}
void unload_all_plugins()
{
    for (HMODULE plugin: pluginManager.loaded_plugins) 
    {
        if (plugin != NULL) 
        {
            FreeLibrary(plugin);
            std::cout << "已卸载插件: " << plugin << std::endl;
        }
    }
}
bool match(std::string fileName)
{
    return search_plugins(fileName);
}
#include "include/rang_print.h"
#include <iostream>
#include <filesystem>
#include <Windows.h>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cctype>
#include "include/plugin.h"
#include "include/plugin_error.h"

using namespace std;
namespace fs = std::filesystem;
// 全局变量
map<string, ExtensionInfo> g_extensions;
vector<HMODULE> g_loaded_plugins;
const char *PLUGIN_DIR = "plugin";
// 主程序接口函数
void PluginManager::show_all_loaded_plugins()
{
    rang_print(CMD_DEBUG,"[debug]plugin.cpp:22->已加载的插件列表: ");
    for (auto it = g_extensions.begin(); it != g_extensions.end(); ++it)
    {
        cout << CMD_DEBUG << "插件: " << it->second.plugin_name << ", 扩展名: " << it->second.extension << ", 句柄: " << it->second.plugin_handle << CMD_RESET << endl;
    }
}
ExtensionInfo* match(std::string fileName)
{
    // 初始化时加载所有插件
    static bool initialized = false;
    if (!initialized)
    {
        PluginManager::search_plugins(fileName);
        // rang_print(CMD_DEBUG, "插件搜索匹配结果（针对: " + std::to_string(searchResult)")
        initialized = true;
    }
    // 匹配文件
    return PluginManager::match_file(fileName);
}
// 重构后的函数 匹配单个封包文件对应的插件
ExtensionInfo* match2(std::string fileName)
{
    // static bool plugins_loaded = false;
    // if (!plugins_loaded)
    // {
    //     PluginManager::load_all_plugins();
    //     plugins_loaded = true;
    // }
    cout << CMD_DEBUG << "[debug]开始匹配文件: " << fileName << CMD_RESET << endl;
    cout << CMD_DEBUG << "[debug]当前注册的扩展名数量: " << g_extensions.size() << CMD_RESET << endl;
    if (g_extensions.empty()) {
        cout << CMD_ERROR << "[debug]警告: 全局插件表为空，请先调用load_all_plugins()" << CMD_RESET << endl;
        return nullptr;
    }
    for (auto it = g_extensions.begin(); it != g_extensions.end(); ++it)
    {
        ExtensionInfo &each = it->second;
        cout << CMD_DEBUG << "[debug]plugin.cpp:51->检查插件每个插件: " << each.plugin_name << ", 扩展名: " << each.extension << CMD_RESET << endl;
        // 验证函数完整性
        if (each.operation && each.operation->match)
        {
            if (each.operation->match(fileName))
            {
                cout << CMD_DEBUG << "[debug]plugin.cpp:57->调用 " << each.plugin_name << " 的匹配函数..." << CMD_RESET << endl;
                string message = "[debug][插件管理器] 匹配成功: " + each.plugin_name;
                rang_print(CMD_DEBUG, message);
                return &each;
            }
            else{
                 cout << CMD_DEBUG << "[debug]插件 " << each.plugin_name << " 匹配失败，继续检查下一个插件" << CMD_RESET << endl;
                 // 继续检查下一个插件，不返回
            }
        }
        else
        {
            cerr << CMD_ERROR << "错误: 插件 " << each.plugin_name << " 的operation或match函数为空" << CMD_RESET << endl;
            // 继续检查下一个插件
        }
    }
    cout << CMD_ERROR << "[debug]没有找到匹配的插件" << CMD_RESET << endl;
    return nullptr;
}
// 在指定源封包目录下匹配文件
ExtensionInfo* match_dir(std::string dirName)
{
    // 初始化时加载所有插件
    static bool initialized = false;
    if (!initialized)
    {
        PluginManager::search_plugins(dirName);
        initialized = true;
    }
    return PluginManager::match_file_in_dir(dirName);
}
// 被match_file_in_dir调用
ExtensionInfo* match_plugin(std::string &fileName)
{
    for(auto it = g_extensions.begin(); it != g_extensions.end(); ++it)
    {
        ExtensionInfo& each = it->second;
        if(each.operation->match(fileName))
        {
            return &each;
        }
    }
    return nullptr;
}
// 添加扩展名
int PluginManager::add_extension(struct plugin *plugin,
                                 const char *extension,
                                 const char *replace_extension,
                                 struct plugin_ext_operation *operation,
                                 unsigned long flags,std::string& plugin_name)
{
    if (!extension || !operation)
    {
        return -1;
    }

    ExtensionInfo info;
    info.extension = extension;
    if (replace_extension)
    {
        info.replace_extension = replace_extension;
    }
    info.operation = operation;
    info.flags = flags;
    info.plugin_name = plugin_name;

    // 这里需要获取当前插件的句柄
    // 为了简化，我们假设最后一个加载的插件就是当前插件
    if (!g_loaded_plugins.empty())
    {
        info.plugin_handle = g_loaded_plugins.back();
    }

    // 添加到映射表
    string extKey = extension;
    transform(extKey.begin(), extKey.end(), extKey.begin(), ::toupper);
    g_extensions[extKey] = info;
    string message = "[debug][插件管理器] 注册扩展名: " + extKey;
    rang_print(CMD_DEBUG,message);
    // cout << "[debug][插件管理器] 注册扩展名: " << extension;
    if(!info.replace_extension.empty())
    {
        cout << " -> " << info.replace_extension;
    }
    cout << " (flags: " << flags << ")" << endl;

    return 0;
}

// 搜索并加载插件(针对单个封包文件)
bool PluginManager::search_plugins(std::string &fileName)
{
    if (!fs::exists(PLUGIN_DIR) || !fs::is_directory(PLUGIN_DIR))
    {
        string message = "目录不存在或不是有效目录: " + string(PLUGIN_DIR) ;
        rang_print(CMD_ERROR,message);
        // cerr << "目录不存在或不是有效目录: " << PLUGIN_DIR << endl;
        return false;
    }

    bool found = false;

    for (const auto &entry : fs::directory_iterator(PLUGIN_DIR))
    {
        if (entry.is_regular_file() && entry.path().extension() == ".dll")
        {
            string dllPath = entry.path().string();
            string message = "[debug][插件管理器] 找到DLL文件: " + dllPath;
            rang_print(CMD_DEBUG,message);
            // cout << "[debug]找到DLL文件: " << dllPath << endl;

            HMODULE plugin = LoadLibraryA(dllPath.c_str());
            if (plugin)
            {
                g_loaded_plugins.push_back(plugin);
                rang_print(CMD_DEBUG,"[debug]DLL加载成功: ");
                // cout << "[debug]DLL加载成功: " << plugin << endl;

                // 获取注册函数
                register_plugin_t register_func =
                    (register_plugin_t)GetProcAddress(plugin, "register_plugin");

                if (register_func)
                {
                    // 创建回调结构体
                    struct plugin_register_callback callback;
                    callback.plugin = NULL; // 这里可以传递主程序的结构
                    callback.add_extension = PluginManager::add_extension;

                    // 调用插件注册函数
                    if (register_func(&callback) == 0)
                    {
                        std::cout << "插件注册成功" << std::endl;
                    }
                    else
                    {
                        cerr << "插件注册失败" << endl;
                    }
                }
                else
                {
                    cerr << "未找到注册函数: register_plugin" << endl;
                }

                // 获取插件信息
                show_plugin_info_t info_func =
                    (show_plugin_info_t)GetProcAddress(plugin, "show_plugin_info");

                if (info_func)
                {
                    struct plugin_information info;
                    info_func(&info);
                    cout << "插件信息:" << endl;
                    cout << "  系统: " << info.system << endl;
                    cout << "  版本: " << info.revision << endl;
                    cout << "  作者: " << info.author << endl;
                    cout << "  支持: " << info.package << endl;
                }
            }
            else
            {
                rang_print(CMD_ERROR,"DLL加载失败" + GetLastError());
                // cerr << "DLL加载失败: " << GetLastError() << endl;
            }
        }
    }

    return found;
}
// 提取单个封包文件
bool PluginManager::extract_file(std::string& packagePath, std::string& outputDir, ExtensionInfo &info)
{
    if (info.operation->extract_resource)
    {
        cout << "开始提取资源..." << endl;
        int result = info.operation->extract_resource(packagePath, outputDir);
        if (result == PLUGIN_SUCCESS)
        {
            rang_print(CMD_SUCCESS,"plugin.cpp:250->资源提取成功");
            // cout << "资源提取成功" << endl;
            return true;
        }
        else
        {
            rang_print(CMD_ERROR,"plugin.cpp:250->资源提取失败，错误码");
            cout << result << endl;
            // cerr << "资源提取失败，错误码: " << result << endl;
            return false;
        }
    }
    else{
        std::string message =" 未找到资源提取函数: extract_resource";
        rang_print(CMD_ERROR,message);
        return false;
    }
}
bool PluginManager::extract_directory(std::string& packagePath, std::string& outputDir, ExtensionInfo& info)
{
    if (info.operation->extract_directory)
    {
        cout << "plugin.cpp:261->extract_directory()->开始提取资源..." << endl;
        int result = info.operation->extract_directory(packagePath, outputDir);
        if (result == PLUGIN_SUCCESS)
        {
             rang_print(CMD_SUCCESS,"plugin.cpp:269->资源提取成功");
            // cout << "资源提取成功" << endl;
            return true;
        }
        else
        {
            rang_print(CMD_ERROR,"plugin.cpp:275->资源提取失败，错误码" + result);
            // cerr << "资源提取失败，错误码: " << result << endl;
            return false;
        }
    }
    else{
        std::string message =" 未找到资源提取函数: extract_directory";
        rang_print(CMD_ERROR,message);
        return false;
    }
}
// 卸载所有插件
void PluginManager::unload_all_plugins()
{
    for (HMODULE plugin : g_loaded_plugins)
    {
        if (plugin)
        {
            FreeLibrary(plugin);
            cout << "已卸载插件: " << plugin << endl;
        }
    }
    g_loaded_plugins.clear();
    g_extensions.clear();
}
// 根据文件扩展名匹配插件并返回插件信息
ExtensionInfo* PluginManager::match_file(std::string &fileName)
{
    ExtensionInfo* returnInfo;
    bool extMatch = false;
    if (fileName.empty())
        extMatch = false;

    // 获取文件扩展名
    size_t dotPos = fileName.find_last_of('.');
    if (dotPos == string::npos)
    {
        extMatch = false;
    }

    string ext = fileName.substr(dotPos);
    transform(ext.begin(), ext.end(), ext.begin(), ::toupper);

    // 查找对应的扩展名处理
    auto it = g_extensions.find(ext);
    if (it != g_extensions.end())
    {
        ExtensionInfo &info = it->second;
        returnInfo = &it->second;
        // 调用匹配函数
        if (info.operation && info.operation->match)
        {
            if (info.operation->match(fileName))
            {
                cout << "plugin.cpp:文件匹配成功: " << fileName << endl;
                HMODULE plugin = info.plugin_handle;
                char path[MAX_PATH];
                DWORD length = GetModuleFileNameA(plugin, path, MAX_PATH);
                if (length > 0)
                {
                    std::string fullPath(path);
                    // 提取文件名部分
                    std::string::size_type pos = fullPath.find_last_of("\\/");
                    std::string pluginName = (pos != std::string::npos)
                                                 ? fullPath.substr(pos + 1)
                                                 : fullPath;
                    std::cout << "DLL文件名: " << pluginName << std::endl;
                    std::cout << "完整路径: " << fullPath << std::endl;
                    cout << "使用的插件: " << pluginName << endl;
                }
                else
                {
                    cerr << "获取插件路径失败" << endl;
                }
                return &info;
            }
        }
    }

    // 检查文件名匹配（对于 SEEN.TXT 这样的特殊文件）
    for (auto &pair : g_extensions)
    {
        ExtensionInfo &info = pair.second;
        if (info.operation && info.operation->match)
        {
            if (info.operation->match(fileName))
            {
                cout << "文件名匹配成功: " << fileName << endl;
                extMatch = true;
            }
        }
    }
    if (extMatch)
    {
        rang_print(CMD_SUCCESS,"文件名匹配成功");
        // cout << "文件名匹配成功: " << fileName << endl;
        cout << "使用的插件: " << returnInfo->plugin_name << endl;
        return returnInfo;
    }
    else{
        return nullptr;
    }
}
// 在封包目录下匹配插件
ExtensionInfo* PluginManager::match_file_in_dir(std::string &dirName)
{
    ExtensionInfo *returnInfo;
    if (!fs::exists(dirName) || !fs::is_directory(dirName))
    {
        std::string message = "目录不存在或不是有效目录: " + dirName;
        rang_print(CMD_ERROR, message);
        returnInfo = nullptr;
        return returnInfo;
    }
    else
    {
        for (const auto &entry : fs::directory_iterator(dirName))
        {
            if (entry.is_regular_file())
            {
                string entryPath = entry.path().string();
                cout << CMD_DEBUG << "[debug]找到封包文件: " << entryPath << CMD_RESET << endl;
                // 获取文件扩展名
                size_t dotPos = entryPath.find_last_of('.');
                /*if (dotPos == string::npos)
                {
                    extMatch = false;
                }*/
                string ext = entryPath.substr(dotPos);
                transform(ext.begin(), ext.end(), ext.begin(), ::toupper);
                // 先用扩展名，如果不行，再用文件名
                returnInfo = match_plugin(ext);
                return returnInfo;
            }
        }
    }
    return returnInfo;
}
void PluginManager::load_all_plugins()
{
    cout << CMD_DEBUG << "[debug]开始加载插件，目录: " << PLUGIN_DIR << CMD_RESET << endl;
    if (!fs::exists(PLUGIN_DIR) || !fs::is_directory(PLUGIN_DIR))
    {
        cerr << CMD_ERROR << "插件目录不存在: " << PLUGIN_DIR << CMD_RESET << endl;
        return;
    }
    for (const auto &entry : fs::directory_iterator(PLUGIN_DIR))
    {
        string dllPath = entry.path().string();
        string message = "[debug][插件管理器] 找到DLL文件: " + dllPath;
        rang_print(CMD_DEBUG, message);

        HMODULE plugin = LoadLibraryA(dllPath.c_str());
        if (plugin)
        {
            g_loaded_plugins.push_back(plugin);
            rang_print(CMD_DEBUG, "[debug]DLL加载成功: ");
            // 获取注册函数
            register_plugin_t register_func =
                (register_plugin_t)GetProcAddress(plugin, "register_plugin");

            if (register_func)
            {
                // 创建回调结构体
                struct plugin_register_callback callback;
                callback.plugin = NULL; // 这里可以传递主程序的结构
                callback.add_extension = PluginManager::add_extension;
                // 调用插件注册函数
                if(register_func(&callback) == 0)
                {
                    std::cout << "插件注册成功" << std::endl;
                }
                else
                {
                    cerr << "插件注册失败" << endl;
                }
            }
            else
            {
                cerr << "未找到注册函数: register_plugin" << endl;
            }

            // 获取插件信息
            show_plugin_info_t info_func =
                (show_plugin_info_t)GetProcAddress(plugin, "show_plugin_info");

            if (info_func)
            {
                struct plugin_information info;
                info_func(&info);
                cout << "插件信息:" << endl;
                cout << "  系统: " << info.system << endl;
                cout << "  版本: " << info.revision << endl;
                cout << "  作者: " << info.author << endl;
                cout << "  支持: " << info.package << endl;
            }
            cout << CMD_DEBUG << "[debug]插件加载完成，总共加载: " << g_loaded_plugins.size() << " 个插件，注册扩展名: " << g_extensions.size() << " 个" << CMD_RESET << endl;
        }
        else
        {
            rang_print(CMD_ERROR, "DLL加载失败" + GetLastError());
            // cerr << "DLL加载失败: " << GetLastError() << endl;
        }
    }
}
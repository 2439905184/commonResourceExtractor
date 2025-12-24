#include <iostream>
#include <filesystem>
#include <Windows.h>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cctype>
#include "include/plugin.h"

using namespace std;
namespace fs = std::filesystem;

// 扩展名信息结构
struct ExtensionInfo {
    string extension;
    string replace_extension;
    plugin_ext_operation* operation;
    unsigned long flags;
    HMODULE plugin_handle;
};

// 全局变量
map<string, ExtensionInfo> g_extensions;
vector<HMODULE> g_loaded_plugins;
const char* PLUGIN_DIR = "plugin";

// 插件管理类
class PluginManager
{
    public:
    // 添加扩展名
    static int add_extension(struct plugin* plugin, 
                            const char* extension, 
                            const char* replace_extension,
                            struct plugin_ext_operation* operation, 
                            unsigned long flags) {
        if (!extension || !operation) {
            return -1;
        }
        
        ExtensionInfo info;
        info.extension = extension;
        if (replace_extension) {
            info.replace_extension = replace_extension;
        }
        info.operation = operation;
        info.flags = flags;
        
        // 这里需要获取当前插件的句柄
        // 为了简化，我们假设最后一个加载的插件就是当前插件
        if (!g_loaded_plugins.empty()) {
            info.plugin_handle = g_loaded_plugins.back();
        }
        
        // 添加到映射表
        string extKey = extension;
        transform(extKey.begin(), extKey.end(), extKey.begin(), ::toupper);
        g_extensions[extKey] = info;
        
        cout << "[插件管理器] 注册扩展名: " << extension;
        if (!info.replace_extension.empty()) {
            cout << " -> " << info.replace_extension;
        }
        cout << " (flags: " << flags << ")" << endl;
        
        return 0;
    }
    
    // 搜索并加载插件
    static bool search_plugins(const string& fileName) {
        if (!fs::exists(PLUGIN_DIR) || !fs::is_directory(PLUGIN_DIR)) {
            cerr << "目录不存在或不是有效目录: " << PLUGIN_DIR << endl;
            return false;
        }
        
        bool found = false;
        
        for (const auto& entry : fs::directory_iterator(PLUGIN_DIR)) {
            if (entry.is_regular_file() && entry.path().extension() == ".dll") {
                string dllPath = entry.path().string();
                cout << "找到DLL文件: " << dllPath << endl;
                
                HMODULE plugin = LoadLibraryA(dllPath.c_str());
                if (plugin) {
                    g_loaded_plugins.push_back(plugin);
                    cout << "DLL加载成功: " << plugin << endl;
                    
                    // 获取注册函数
                    register_plugin_t register_func = 
                        (register_plugin_t)GetProcAddress(plugin, "AVG32_register_plugin");
                    
                    if (register_func) {
                        // 创建回调结构体
                        struct plugin_register_callback callback;
                        callback.plugin = NULL; // 这里可以传递主程序的结构
                        callback.add_extension = PluginManager::add_extension;
                        
                        // 调用插件注册函数
                        if (register_func(&callback) == 0) {
                            cout << "插件注册成功" << endl;
                        } else {
                            cerr << "插件注册失败" << endl;
                        }
                    } else {
                        cerr << "未找到注册函数: AVG32_register_plugin" << endl;
                    }
                    
                    // 获取插件信息
                    show_plugin_info_t info_func = 
                        (show_plugin_info_t)GetProcAddress(plugin, "AVG32_show_plugin_info");
                    
                    if (info_func) {
                        struct plugin_information info;
                        info_func(&info);
                        cout << "插件信息:" << endl;
                        cout << "  系统: " << info.system << endl;
                        cout << "  版本: " << info.revision << endl;
                        cout << "  作者: " << info.author << endl;
                        cout << "  支持: " << info.package << endl;
                    }
                    
                } else {
                    cerr << "DLL加载失败: " << GetLastError() << endl;
                }
            }
        }
        
        return found;
    }
    
    // 匹配文件
    static bool match_file(const string& fileName) {
        if (fileName.empty()) return false;
        
        // 获取文件扩展名
        size_t dotPos = fileName.find_last_of('.');
        if (dotPos == string::npos) {
            return false;
        }
        
        string ext = fileName.substr(dotPos);
        transform(ext.begin(), ext.end(), ext.begin(), ::toupper);
        
        // 查找对应的扩展名处理
        auto it = g_extensions.find(ext);
        if (it != g_extensions.end()) {
            ExtensionInfo& info = it->second;
            
            // 调用匹配函数
            if (info.operation && info.operation->match) {
                if (info.operation->match(fileName.c_str())) {
                    cout << "文件匹配成功: " << fileName << endl;
                    
                    // 调用提取函数
                    if (info.operation->extract_resource) {
                        cout << "开始提取资源..." << endl;
                        int result = info.operation->extract_resource(fileName.c_str());
                        if (result == PLUGIN_SUCCESS) {
                            cout << "资源提取成功" << endl;
                            return true;
                        } else {
                            cerr << "资源提取失败，错误码: " << result << endl;
                        }
                    }
                }
            }
        }
        
        // 检查文件名匹配（对于 SEEN.TXT 这样的特殊文件）
        for (auto& pair : g_extensions) {
            ExtensionInfo& info = pair.second;
            if (info.operation && info.operation->match) {
                if (info.operation->match(fileName.c_str())) {
                    cout << "文件名匹配成功: " << fileName << endl;
                    return true;
                }
            }
        }
        
        return false;
    }
    
    // 卸载所有插件
    static void unload_all_plugins() {
        for (HMODULE plugin : g_loaded_plugins) {
            if (plugin) {
                FreeLibrary(plugin);
                cout << "已卸载插件: " << plugin << endl;
            }
        }
        g_loaded_plugins.clear();
        g_extensions.clear();
    }
};

// 主程序接口函数
bool match(const string fileName) {
    // 初始化时加载所有插件
    static bool initialized = false;
    if (!initialized) {
        PluginManager::search_plugins(fileName);
        initialized = true;
    }
    
    // 匹配文件
    return PluginManager::match_file(fileName);
}
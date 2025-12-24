#include <iostream>
#include <vector>
#include <Windows.h>
#include <filesystem>
#include "string.h"
#include "include/plugin.h"
#include "include/CLI11.hpp"
#include "version.h"

using namespace std;
namespace fs = std::filesystem;
vector<HMODULE> loaded_plugins;

static void search_plugins_and_show_info(const string& pluginDir) {
    if (!fs::exists(pluginDir) || !fs::is_directory(pluginDir)) {
        cerr << "目录不存在或不是有效目录: " << pluginDir << endl;
        return;
    }
    
    for (const auto& entry : fs::directory_iterator(pluginDir)) {
        if (entry.is_regular_file() && entry.path().extension() == ".dll") {
            string dllPath = entry.path().string();
            cout << "找到DLL文件: " << dllPath << endl;
            
            HMODULE plugin = LoadLibraryA(dllPath.c_str());
            if (plugin) {
                loaded_plugins.push_back(plugin);
                cout << "DLL加载成功: " << dllPath << endl;                    
                
                // 获取插件信息
                show_plugin_info_t info_func = 
                    (show_plugin_info_t)GetProcAddress(plugin, "show_plugin_info");
                
                if (info_func) {
                    struct plugin_information info;
                    info_func(&info);
                    cout << "插件信息:" << endl;
                    cout << "  系统: " << info.system << endl;
                    cout << "  版本: " << info.revision << endl;
                    cout << "  作者: " << info.author << endl;
                    cout << "  支持: " << info.package << endl;
                    cout << endl;
                } else {
                    cout << "  警告: 未找到插件信息函数" << endl << endl;
                }
                
            } else {
                cerr << "DLL加载失败: " << GetLastError() << endl;
            }
        }
    }
}
int main(int argc, char *argv[]) {
    if(argc == 1) {
        cout << "用法: commonResourceExtractor [参数]" << endl;
        cout << "用法: commonResourceExtractor --list 显示所有已安装插件信息" << endl;
        cout << "用法: commonResourceExtractor --version 显示版本信息" << endl;
        cout << "用法: commonResourceExtractor -V 显示版本信息" << endl;
        cout << "用法: commonResourceExtractor -f 指定要转换的单个文件" << endl;
        cout << "用法: commonResourceExtractor -p 指定要批量转换的目录" << endl;
        cout << "用法: commonResourceExtractor -o 指定输出的目录（默认output）" << endl;
        cout << "用法: commonResourceExtractor --verbose是否开启详细输出" << endl;
        cout << "commonResourceExtractor -f [fileName]" << endl;
        cout << "commonResourceExtractor -f [fileName] -o [outputDirectory]" << endl;
        cout << "commonResourceExtractor -p [dirName] -o [outputDirectory] --verbose" << endl;
        return 1;
    }
    
    CLI::App app{"commonResourceExtractor"};
    string fileName;
    string pathDir;
    string outputDir = "output";
    bool show_version = false;
    bool listPlugins = false;
    bool verbose = false;
    
    // 添加选项
    app.add_option("-f,--file", fileName, "文件名");
    app.add_option("-p,--path", pathDir, "目录名");
    app.add_option("-o,--output", outputDir, "输出目录");
    app.add_flag("-v,--verbose", verbose, "详细模式");
    app.add_flag("-V,--version", show_version, "显示版本信息");
    app.add_flag("--list", listPlugins, "显示所有已安装插件信息");
    
    try {
        app.parse(argc, argv);
        
        // 首先处理不需要文件/目录参数的选项
        if(show_version) {
            std::cout << "=================================" << std::endl;
            std::cout << PROJECT_NAME << " 版本 " << PROJECT_VERSION << std::endl;
            std::cout << "构建时间: " << BUILD_DATE << " " << BUILD_TIME << std::endl;
            std::cout << "构建类型: " << BUILD_TYPE << std::endl;
            std::cout << "版权所有: " << PROJECT_COPYRIGHT << std::endl;
            std::cout << "=================================" << std::endl;
            return 0; // 显示版本后直接退出
        }
        
        if(listPlugins) {
            cout << "已安装的插件列表:" << endl;
            search_plugins_and_show_info("plugin");
            // 清理加载的 DLL
            for (HMODULE plugin : loaded_plugins) {
                FreeLibrary(plugin);
            }
            return 0; // 显示插件信息后退出
        }
        
        // 检查是否提供了必要的参数 (-f 或 -p)
        bool hasFile = app.count("-f") > 0;
        bool hasPath = app.count("-p") > 0;
        
        if (!hasFile && !hasPath) {
            cout << "错误: 必须指定 -f 或 -p 参数（除非使用 --list 或 --version）\n" << endl;
            cout << app.help() << endl;
            return 1;
        }
        
        // 检查互斥关系
        if (hasFile && hasPath) {
            cout << "错误: -f 和 -p 参数不能同时使用\n" << endl;
            cout << app.help() << endl;
            return 1;
        }
        
        if (verbose) {
            cout << "详细模式已启用" << endl;
        }
        
        if (hasFile) {
            cout << "文件: " << fileName << " 输出到: " << outputDir << endl;
            ExtensionInfo info = match(fileName);
            cout << "[debug]ExtensionInfo变量：" << endl;
            if(info.plugin_handle)
            {
                cout << "main.cpp135:文件匹配成功!" << endl;
                PluginManager pluginManager;
                pluginManager.extract_file(fileName, outputDir,info);
            }
             else {
                cout << "文件处理失败或无匹配插件!" << endl;
            }
        } else if (hasPath) {
            cout << "目录模式: " << pathDir << " 输出到: " << outputDir << endl;
            // 这里可以实现目录批量处理
        }
        
    } catch (const CLI::ParseError &e) {
        cout << e.what() << endl;
        cout << app.help() << endl;
        return app.exit(e);
    }
    
    // 清理加载的 DLL
    for (HMODULE plugin : loaded_plugins) {
        FreeLibrary(plugin);
    }
    
    return 0;
}
#include "include/cmd.h"
#include <iostream>
#include <vector>
#include <Windows.h>
#include <filesystem>
#include "string.h"
#include "include/plugin.h"
#include "include/CLI11.hpp"
#include "include/global.h"
#include "version.h"

using namespace std;
namespace fs = std::filesystem;
vector<HMODULE> loaded_plugins;

static void search_plugins_and_show_info(const string& pluginDir) {
    if (!fs::exists(pluginDir) || !fs::is_directory(pluginDir)) {
        cerr << CMD_ERROR << "目录不存在或不是有效目录: " << pluginDir << CMD_RESET << endl;
        return;
    }
    
    for (const auto& entry : fs::directory_iterator(pluginDir)) {
        if (entry.is_regular_file() && entry.path().extension() == ".dll") {
            string dllPath = entry.path().string();
            cout << CMD_DEBUG << "[debug]找到DLL文件: " << dllPath << CMD_RESET << endl;
            
            HMODULE plugin = LoadLibraryA(dllPath.c_str());
            if (plugin) {
                loaded_plugins.push_back(plugin);
                cout << CMD_SUCCESS << "DLL加载成功: " << dllPath << CMD_RESET << endl;                    
                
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
                    cout << CMD_ERROR << "  警告: 未找到插件信息函数" << CMD_RESET << endl;
                }
                
            } else {
                cerr << CMD_ERROR << "DLL加载失败: " << GetLastError() << CMD_RESET << endl;
            }
        }
    }
}
int main(int argc, char *argv[]) {
    if(argc == 1) {
        cout <<"用法: commonResourceExtractor [参数]" << endl;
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
        PluginManager pluginManager;
        std::cout << CMD_DEBUG << "main.cpp:89->[debug]正在加载插件..." << CMD_RESET << std::endl;
        pluginManager.load_all_plugins();
        pluginManager.show_all_loaded_plugins();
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
            cout << CMD_ERROR << "错误: 必须指定 -f 或 -p 参数（除非使用 --list 或 --version）\n" << CMD_RESET << endl;
            cout << app.help() << endl;
            return 1;
        }
        
        // 检查互斥关系
        if (hasFile && hasPath) {
            cout << CMD_ERROR << "错误: -f 和 -p 参数不能同时使用\n" << CMD_RESET<< endl;
            cout << app.help() << endl;
            return 1;
        }
        
        if (verbose) {
            cout << "详细模式已启用" << endl;
        }
        
        if (hasFile) {
            cout << CMD_DEBUG << "[debug]文件: " << fileName << " 输出到: " << outputDir << CMD_RESET << endl;
            ExtensionInfo* info = match2(fileName);
            if(info == nullptr || info->operation == nullptr)
            {
                cerr << CMD_ERROR << "main.cpp:138->无匹配插件!" << CMD_RESET << endl;
                cerr << CMD_ERROR << "main.cpp:138->ExtensionInfo无operation函数!" << CMD_RESET << endl;
            }
            else if(info->plugin_handle == nullptr) 
            {
                 cerr << CMD_ERROR << "插件句柄为空!" << CMD_RESET << endl;
            }
            else{
                cout << CMD_DEBUG << "[debug]main.cpp:147->文件与插件匹配成功!" << CMD_RESET << endl;
                cout << CMD_DEBUG << "[debug]main.cpp:148->使用插件: " << info->plugin_name << CMD_RESET << endl;
                // PluginManager pluginManager;
                pluginManager.extract_file(fileName, outputDir, *info);
            }
        } else if (hasPath)
        {
            cout << CMD_DEBUG << "[debug]目录模式: " << pathDir << " 输出到: " << outputDir << CMD_RESET << endl;
            ExtensionInfo* info = match_dir(pathDir);
            if (info == nullptr || info->operation == nullptr)
            {
                cerr << CMD_ERROR << "main.cpp:155->无匹配插件!" << CMD_RESET << endl;
                cerr << CMD_ERROR << "main.cpp:156->ExtensionInfo无operation函数!" << CMD_RESET << endl;
            }
            else if(info->plugin_handle == nullptr) 
            {
                 cerr << CMD_ERROR << "插件句柄为空!" << CMD_RESET << endl;
            }
            else
            {
                cout << CMD_DEBUG << "[debug]main.cpp:文件与插件匹配成功!" << CMD_RESET << endl;
                pluginManager.extract_directory(pathDir, outputDir, *info);
                // for(auto& file : Global::toProcessPackageFiles)
                // {
                //     pluginManager.extract_directory(file, outputDir, *info);
                // }
            }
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
#include "include/cmd.h"
#include <iostream>
#include <vector>
#include <Windows.h>
#include <filesystem>
#include "string.h"
#include "include/plugin.h"
#include "include/CLI11.hpp"
#include "include/global.h"
#include "include/lua_plugin.h"
#include "thirdparty/drmingw/exchndl.h"
#include "version.h"

using namespace std;
namespace fs = std::filesystem;
// 不注册所有lua插件，直接指定单个lua文件进行单个插件的注册和调用
bool do_extract_with_lua(string &luaScript, bool isFileMode, bool isDirMode, string fileName, string pathDir, string outputDir)
{
    LuaPluginManager pluginManager;
    // 初始化 Lua
    if (!pluginManager.initialize(Global::luaPluginDir)) 
    {
        cerr << CMD_ERROR << "Lua 插件管理器初始化失败" << CMD_RESET << endl;
        return false;
    }
    // 构建完整路径
    string fullPath;
    if (fs::exists(luaScript))
    {
        // 如果已经提供了完整路径，直接使用
        fullPath = luaScript;
    }
    else
    {
        // 否则尝试从插件目录查找
        fullPath = Global::luaPluginDir + "/" + luaScript;
        if (!fs::exists(fullPath))
        {
            // 再尝试在当前目录查找
            fullPath = luaScript;
            if (!fs::exists(fullPath))
            {
                cerr << CMD_ERROR << "找不到 Lua 脚本: " << luaScript << CMD_RESET << endl;
                return false;
            }
        }
    }
    cout << CMD_DEBUG << __FILE__ << ":" << __LINE__ << "[debug]使用 Lua 脚本: " << fullPath << CMD_RESET << endl;
    // if (!pluginManager.load_plugin(fullPath)) {
    //     cerr << CMD_ERROR << "加载Lua插件失败: " << fullPath << CMD_RESET << endl;
    //     return false;
    // }
    // if (!pluginManager.plugin_exists(pluginManager.currentPlugin.name))
    // {
    //     cerr << CMD_ERROR << "插件未正确加载: " << pluginManager.currentPlugin.name << CMD_RESET << endl;
    //     return false;
    // }

    // bool matchResult = pluginManager.match_file2(fullPath, fileName);
    // 测试调用 Lua 函数
    // bool result = pluginManager.call_function_test(fullPath.c_str(), "call_from_cpp");
    // bool matchResult = pluginManager.match_file2(fullPath, fileName);
    
    if (isFileMode)
    {
        // return pluginManager.extract_file(pluginManager.currentPlugin.name, fileName, outputDir);
        return pluginManager.call_single_lua_extract_directory(fullPath, fileName, outputDir);
    }
    else if(isDirMode)
    {
        // return pluginManager.extract_directory(pluginManager.currentPlugin.name, pathDir, outputDir);
        return pluginManager.call_single_lua_extract_file(fullPath, pathDir, outputDir);
    }
    // return matchResult;
    // return result;
}
bool do_extract_with_plugin(CLI::App& app, bool isFileMode, bool isDirMode, string fileName, string pathDir, string outputDir, PluginManager pluginManager, string pluginName)
{
    ExtensionInfo* info = pluginManager.get_extension_info(pluginName);
    if (isFileMode)
    {
        cout << CMD_DEBUG << "[debug]文件: " << fileName << " 输出到: " << outputDir << CMD_RESET << endl;
        if (info == nullptr || info->operation == nullptr)
        {
            cerr << CMD_ERROR << __FILE__ << __LINE__ << "->无匹配插件!" << CMD_RESET << endl;
            cerr << CMD_ERROR << __FILE__ << __LINE__ << "->ExtensionInfo无operation函数!" << CMD_RESET << endl;
            return false;
        }
        else if (info->plugin_handle == nullptr)
        {
            cerr << CMD_ERROR << "插件句柄为空!" << CMD_RESET << endl;
            return false;
        }
        else
        {
            if(info->operation->extract_resource)
            {
                cout << CMD_DEBUG << "[debug]" << __FILE__ << "文件与插件匹配成功!" << CMD_RESET << endl;
                cout << CMD_DEBUG << "[debug]" << __FILE__ << "使用插件: " << info->plugin_name << CMD_RESET << endl;
                pluginManager.extract_file(fileName, outputDir, *info);
                return true;
            }
            else{
                cerr << CMD_DEBUG << "[error]" << __FILE__ << __LINE__ << "->插件与文件不匹配或者插件没有实现extract_resource函数！" << info->plugin_name << CMD_RESET << endl;
                return false;
            }
        }
    }
    else if (isDirMode)
    {
        cout << CMD_DEBUG << "[debug]目录模式: " << pathDir << " 输出到: " << outputDir << CMD_RESET << endl;
        if (info == nullptr || info->operation == nullptr)
        {
            cerr << CMD_ERROR << "[error]" << __FILE__ << __LINE__ << ">无匹配插件!" << CMD_RESET << endl;
            cerr << CMD_ERROR << "[error]" << __FILE__ << __LINE__ << "->ExtensionInfo无operation函数!" << CMD_RESET << endl;
            return false;
        }
        else if (info->plugin_handle == nullptr)
        {
            cerr << CMD_ERROR <<"[error]" << __FILE__ << __LINE__ << "插件句柄为空!" << CMD_RESET << endl;
            return false;
        }
        else
        {
            if(info->operation->extract_directory)
            {
                cout << CMD_DEBUG << "[debug]" << __FILE__ << "文件与插件匹配成功!" << CMD_RESET << endl;
                cout << CMD_DEBUG << "[debug]" << __FILE__ << "使用插件: " << info->plugin_name << CMD_RESET << endl;
                pluginManager.extract_directory(pathDir, outputDir, *info);
                return true;
            }
            else{
                cerr << CMD_DEBUG << "[error]" << __FILE__ << __LINE__ << "->插件与文件不匹配或者插件没有实现extract_directory函数！" << info->plugin_name << CMD_RESET << endl;
                return false;
            }
        }
    }
    else if (isFileMode && isDirMode)
    {
        cout << CMD_ERROR << "错误: -f 和 -p 参数不能同时使用\n"
             << CMD_RESET << endl;
        cout << app.help() << endl;
        return false;
    }
    else
    {
        cout << CMD_ERROR << "错误: 必须指定 -f 或 -p 参数（除非使用 --list 或 --version）\n"
             << CMD_RESET << endl;
        cout << app.help() << endl;
        return false;
    }
}
bool do_extract(CLI::App& app, bool isFileMode, bool isDirMode, string fileName, string pathDir, string outputDir, PluginManager pluginManager)
{
    if(isFileMode)
    {
        cout << CMD_DEBUG << "[debug]文件: " << fileName << " 输出到: " << outputDir << CMD_RESET << endl;
        ExtensionInfo *info = match2(fileName);
        if (info == nullptr || info->operation == nullptr)
        {
            cerr << CMD_ERROR << "main.cpp:138->无匹配插件!" << CMD_RESET << endl;
            cerr << CMD_ERROR << "main.cpp:138->ExtensionInfo无operation函数!" << CMD_RESET << endl;
            return false;
        }
        else if (info->plugin_handle == nullptr)
        {
            cerr << CMD_ERROR << "插件句柄为空!" << CMD_RESET << endl;
            return false;
        }
        else
        {
            cout << CMD_DEBUG << "[debug]main.cpp:147->文件与插件匹配成功!" << CMD_RESET << endl;
            cout << CMD_DEBUG << "[debug]main.cpp:148->使用插件: " << info->plugin_name << CMD_RESET << endl;
            // PluginManager pluginManager;
            pluginManager.extract_file(fileName, outputDir, *info);
            return true;
        }
    }
    else if(isDirMode)
    {
        cout << CMD_DEBUG << "[debug]目录模式: " << pathDir << " 输出到: " << outputDir << CMD_RESET << endl;
        ExtensionInfo *info = match_dir(pathDir);
        if (info == nullptr || info->operation == nullptr)
        {
            cerr << CMD_ERROR << "main.cpp:155->无匹配插件!" << CMD_RESET << endl;
            cerr << CMD_ERROR << "main.cpp:156->ExtensionInfo无operation函数!" << CMD_RESET << endl;
            return false;
        }
        else if (info->plugin_handle == nullptr)
        {
            cerr << CMD_ERROR << "插件句柄为空!" << CMD_RESET << endl;
            return false;
        }
        else
        {
            cout << CMD_DEBUG << "[debug]main.cpp:文件与插件匹配成功!" << CMD_RESET << endl;
            pluginManager.extract_directory(pathDir, outputDir, *info);
            return true;
            // for(auto& file : Global::toProcessPackageFiles)
            // {
            //     pluginManager.extract_directory(file, outputDir, *info);
            // }
        }
    }
    else if(isFileMode && isDirMode) 
    {
        cout << CMD_ERROR << "错误: -f 和 -p 参数不能同时使用\n"<< CMD_RESET << endl;
        cout << app.help() << endl;
        return false;
    }
    else{
        cout << CMD_ERROR << "错误: 必须指定 -f 或 -p 参数（除非使用 --list 或 --version）\n" << CMD_RESET << endl;
        cout << app.help() << endl;
        return false;
    }
}
void clean_all_dll(PluginManager pluginManager)
{
    for (HMODULE plugin : pluginManager.get_all_plugins_g_loaded_plugins())
    {
        FreeLibrary(plugin);
    }
}
int main(int argc, char *argv[]) 
{
    ExcHndlInit();
    if(argc == 1) {
        cout << "commonResourceExtractor [参数]" << endl;
        cout << "commonResourceExtractor -f [fileName]" << endl;
        cout << "commonResourceExtractor -o [outputDirectory]" << endl;
        cout << "commonResourceExtractor -p [dirName]" << endl;
        cout << "commonResourceExtractor -P [pluginName]" << endl;
        cout << "commonResourceExtractor --plugin [pluginName]" << endl;
        cout << "commonResourceExtractor -m [pluginMode]" << endl;
        cout << "commonResourceExtractor --mode [pluginMode]" << endl;
        cout << "commonResourceExtractor --list 显示所有已安装插件信息" << endl;
        cout << "commonResourceExtractor --verbose 是否开启详细输出" << endl;
        cout << "commonResourceExtractor --version 显示版本信息" << endl;
        cout << "commonResourceExtractor -V 显示版本信息" << endl;
        cout << "更多帮助请查看readme.md" << endl;
        return 1;
    }
    
    CLI::App app{"commonResourceExtractor"};
    string fileName;
    string pathDir;
    string outputDir = "output";
    string pluginName;
    string pluginMode;
    bool show_version = false;
    bool listPlugins = false;
    bool verbose = false;
    
    // 添加选项
    app.add_option("-f,--file", fileName, "文件名");
    app.add_option("-p,--path", pathDir, "目录名");
    app.add_option("-o,--output", outputDir, "输出目录");
    app.add_option("-P,--plugin",pluginName,"指定插件");
    app.add_option("-m,--mode",pluginMode,"指定模式");
    app.add_flag("-v,--verbose", verbose, "详细模式");
    app.add_flag("-V,--version", show_version, "显示版本信息");
    app.add_flag("--list", listPlugins, "显示所有已安装插件信息");
    
    PluginManager pluginManager;
    try {
        app.parse(argc, argv);
        
        std::cout << CMD_DEBUG << __FILE__ << ":" << __LINE__ << "->[debug]正在加载插件..." << CMD_RESET << std::endl;
        pluginManager.load_all_plugins(verbose);
        // pluginManager.show_all_loaded_plugins();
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
            // search_plugins_and_show_info("plugin");
            pluginManager.show_all_loaded_plugins();
            //clean_all_dll(pluginManager);
            return 0; // 显示插件信息后退出
        }
        
        // 检查是否提供了必要的参数 (-f 或 -p)
        bool hasFile = app.count("-f") > 0;
        bool hasPath = app.count("-p") > 0;
       
        
        if (verbose) {
            cout << "详细模式已启用" << endl;
        }
        // 指定特定插件解包
        if(pluginName != "")
        {
            if(pluginMode != "")
            {
                if(pluginMode == "lua")
                {
                    bool result = do_extract_with_lua(pluginName, hasFile, hasPath, fileName, pathDir, outputDir);

                }
                else if(pluginMode == "dll")
                {
                    bool result = do_extract_with_plugin(app, hasFile, hasPath, fileName, pathDir, outputDir, pluginManager, pluginName);
                    if (result)
                    {
                        cout << CMD_DEBUG << __FILE__ << __LINE__ << "->[debug]已处理完毕!" << CMD_RESET << endl;
                    }
                    else
                    {
                        cout << CMD_ERROR << __FILE__ << __LINE__ << "->[debug]解包失败！" << result << CMD_RESET << endl;
                    }
                }
            }
            else{
                cout << CMD_ERROR << "错误: 必须指定 -m 参数（lua 或 dll）" << CMD_RESET << endl;
            }
            
        }
        else{
            cout << CMD_DEBUG << "main.cpp:137->[debug]未检测到插件参数和插件模式参数，默认使用dll模式进行解包" << CMD_RESET << std::endl;
            bool result = do_extract(app, hasFile, hasPath, fileName, pathDir, outputDir, pluginManager);
            if (result)
            {
                cout << CMD_DEBUG << "[debug]" << __FILE__ << __LINE__ << "->已处理完毕!" << CMD_RESET << endl;
            }
            else
            {
                cout << CMD_ERROR << "[debug]" << __FILE__ << __LINE__ << "->解包失败！" << result << CMD_RESET << endl;
            }
        }
    } catch (const CLI::ParseError &e) {
        cout << e.what() << endl;
        cout << app.help() << endl;
        return app.exit(e);
    }
    // 清理加载的 DLL
    clean_all_dll(pluginManager);
    
    return 0;
}
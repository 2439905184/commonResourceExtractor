#include <iostream>
#include "string.h"
#include "include/plugin.h"
#include "include/CLI11.hpp"
#include "version.h"
using namespace std;
int main(int argc, char *argv[]) {
    if(argc == 1) {
        cout << "用法: commonResourceExtractor.exe [参数]" << endl;
        cout << "用法: commonResourceExtractor.exe --version 显示版本信息" << endl;
        cout << "用法: commonResourceExtractor.exe -V 显示版本信息" << endl;
        cout << "用法: commonResourceExtractor.exe -f 指定要转换的单个文件" << endl;
        cout << "用法: commonResourceExtractor.exe -p 指定要批量转换的目录" << endl;
        cout << "用法: commonResourceExtractor.exe -o 指定输出的目录（默认output）" << endl;
        cout << "用法: commonResourceExtractor.exe --verbose是否开启详细输出" << endl;
        cout << "commonResourceExtractor.exe -f [fileName]" << endl;
        cout << "commonResourceExtractor.exe -f [fileName] -o [outputDirectory]" << endl;
        cout << "commonResourceExtractor.exe -p [dirName] -o [outputDirectory] --verbose" << endl;
        return 1;
    }
    CLI::App app{"commonResourceExtractor"};
    string fileName;
    string outputDir = "output";
    string show_version;
    bool verbose = false;
    
    // 创建互斥选项组
    auto* file_opt = app.add_option("-f,--file", fileName, "文件名");
    auto* dir_opt = app.add_option("-p,--path", outputDir, "目录名");
    // 设置选项互斥
    file_opt->excludes(dir_opt);
    dir_opt->excludes(file_opt);

    app.add_option("-o,--output", outputDir, "输出目录");
    app.add_flag("-v,--verbose", verbose, "详细模式");
    app.add_flag("-V,--version", show_version, "显示版本信息");
    try {
        app.parse(argc, argv);

        if(!show_version.empty())
        {
            std::cout << "=================================" << std::endl;
            std::cout << PROJECT_NAME << " 版本 " << PROJECT_VERSION << std::endl;
            std::cout << "构建时间: " << BUILD_DATE << " " << BUILD_TIME << std::endl;
            std::cout << "构建类型: " << BUILD_TYPE << std::endl;
            std::cout << "版权所有: " << PROJECT_COPYRIGHT << std::endl;
            std::cout << "=================================" << std::endl;
            return 0; // 显示版本后直接退出
        }
        // 检查是否提供了必要的参数 (-f 或 -p)
        bool hasFile = app.count("-f") > 0;
        bool hasDir = app.count("-p") > 0;
        
        if (!hasFile && !hasDir) {
            cout << "错误: 必须指定 -f 或 -p 参数\n" << endl;
            cout << app.help() << endl;
            return 1;
        }
        
        if (verbose) {
            cout << "详细模式已启用" << endl;
        }
        if (hasFile) {
            cout << "文件模式: " << fileName << " 输出到: " << outputDir << endl;
            
            if (match(fileName)) {
                cout << "文件处理成功!" << endl;
            } else {
                cout << "文件处理失败或无匹配插件!" << endl;
            }
        } else if (hasDir) {
            cout << "目录模式: " << outputDir << " 输出到: " << outputDir << endl;
            // 这里可以实现目录批量处理
        }
        
    } catch (const CLI::ParseError &e) {
        cout << e.what() << endl;
        cout << app.help() << endl;
        return app.exit(e);
    }
    
    return 0;
}
#include <iostream>
#include "string.h"
#include "include/plugin.h"
#include "include/CLI11.hpp"

const std::string defaultOutputDir = "output";
int main(int argc, char *argv[])
{
	if(argc == 1)
	{
		std::cout << "用法:commonResourceExtractor.exe [参数]" << std::endl;
		std::cout << "参数 -f [fileName]\n" << std::endl;
        std::cout << "-f [fileName] -o [outputDirectory]\n" << std::endl;
        std::cout << "-p [dirName] -o [outputDirectory] --verbose\n" << std::endl;
		return 1;
	}
	CLI::App app{"commonResourceExtractor"};
	std::string fileName;
	std::string outputDir;
	bool verbose = false;

	  // 创建互斥选项组
    auto* file_opt = app.add_option("-f,--file", fileName, "文件名");
    auto* dir_opt = app.add_option("-p,--path", outputDir, "目录名");
    
    // 设置选项互斥
    file_opt->excludes(dir_opt);
    dir_opt->excludes(file_opt);
    
    app.add_option("-o,--output", outputDir, "输出目录");
    app.add_flag("-v,--verbose", verbose, "详细模式");

	app.allow_extras();

    try {
        app.parse(argc, argv);
        
        // 检查是否提供了必要的参数 (-f 或 -p)
        bool hasFile = app.count("-f") > 0;
        bool hasDir = app.count("-p") > 0;
        
        if (!hasFile && !hasDir) {
            std::cout << "错误: 必须指定 -f 或 -p 参数\n" << std::endl;
            std::cout << app.help() << std::endl;
            return 1;
        }
        
        // 根据参数执行相应操作
        if (hasFile) {
			match(fileName);
        } else if (hasDir) {

        }
        
    } catch (const CLI::ParseError &e) {
        // 显示帮助信息
        std::cout << e.what() << std::endl;
        std::cout << app.help() << std::endl;
        return app.exit(e);
    }
	return 0;
}
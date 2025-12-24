#include "include/mydat_package_format.h"
#include <iostream>

using namespace PackageFormat;

void showUsage() {
    std::cout << "Simple Package Tool" << std::endl;
    std::cout << "Usage:" << std::endl;
    std::cout << "  myDatPackerMain -c <package.pack> -d <directory>    Create package from directory" << std::endl;
    std::cout << "  myDatPackerMain -c <package.pack> -f <files...>     Create package from files" << std::endl;
    std::cout << "  myDatPackerMain -x <package.pack> -o <directory>    Extract package to directory" << std::endl;
    std::cout << "  myDatPackerMain -l <package.pack>                   List package contents" << std::endl;
    std::cout << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        showUsage();
        return 1;
    }
    
    std::string command = argv[1];
    
    if (command == "-c" && argc >= 5) {
        // 创建封包
        std::string package_path = argv[2];
        std::string mode = argv[3];
        
        Packager packager;
        
        if (!packager.createPackage(package_path)) {
            std::cerr << "Error: " << packager.getLastError() << std::endl;
            return 1;
        }
        
        if (mode == "-d" && argc == 5) {
            // 打包目录
            std::string dir_path = argv[4];
            if (!packager.addDirectory(dir_path)) {
                std::cerr << "Error: " << packager.getLastError() << std::endl;
                return 1;
            }
        } else if (mode == "-f") {
            // 打包多个文件
            for (int i = 4; i < argc; ++i) {
                if (!packager.addFile(argv[i])) {
                    std::cerr << "Error: " << packager.getLastError() << std::endl;
                    return 1;
                }
            }
        } else {
            showUsage();
            return 1;
        }
        
        if (!packager.finalize()) {
            std::cerr << "Error: " << packager.getLastError() << std::endl;
            return 1;
        }
        
    } else if (command == "-x" && argc == 5) {
        // 解包
        std::string package_path = argv[2];
        std::string output_dir = argv[4];
        
        Extractor extractor;
        
        if (!extractor.openPackage(package_path)) {
            std::cerr << "Error: " << extractor.getLastError() << std::endl;
            return 1;
        }
        
        if (!extractor.extractAll(output_dir)) {
            std::cerr << "Error: " << extractor.getLastError() << std::endl;
            return 1;
        }
        
        extractor.close();
        
    } else if (command == "-l" && argc == 3) {
        // 列出内容
        std::string package_path = argv[2];
        
        Extractor extractor;
        
        if (!extractor.openPackage(package_path)) {
            std::cerr << "Error: " << extractor.getLastError() << std::endl;
            return 1;
        }
        
        std::cout << "Package contents:" << std::endl;
        std::cout << "=================" << std::endl;
        
        for (const auto& file_name : extractor.listFiles()) {
            auto info = extractor.getFileInfo(file_name);
            std::cout << "  " << file_name 
                      << " (" << info.size << " bytes)" << std::endl;
        }
        
        extractor.close();
        
    } else {
        showUsage();
        return 1;
    }
    
    return 0;
}
#include "include/plugin.h"
#include "string.h"
#include <string>
#include <iostream>
extern "C"__declspec(dllexport) bool AVG32_match(std::string fileName)
{
    //std::string filenameStr = fileName;
    bool endsWithKOE = fileName.substr(fileName.length() - 4) == ".KOE";
    bool endsWithPOT = fileName.substr(fileName.length() - 4) == ".POT";
    bool endsWithCGM = fileName.substr(fileName.length() - 4) == ".CGM";
    return endsWithKOE || endsWithPOT || endsWithCGM;
}
/* 封包资源提取函数 */
extern "C" __declspec(dllexport)  int AVG32_KOE_extract_resource(std::string fileName)
{
	return 0;
}

extern "C" __declspec(dllexport) struct plugin_infomation AVG32_plugin_infomation = 
{
    "Visual Art's",
    "AVG32/16M/TYPE_D",
	".POT .CGM SEEN.TXT .KOE",
	"0.1.0",
    "小沙盒工作室",
    "2025.12.23",	
	""
};

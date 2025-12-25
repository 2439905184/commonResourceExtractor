#include <string>
#include <algorithm>
#include "include/string_utils.h"
// 不区分大小写的扩展名检查
bool string_utils::hasExtension(const std::string& filename, const std::string& extension) 
{
    if (filename.length() < extension.length()) return false;
    
    // 转换为小写比较
    std::string fileExt = filename.substr(filename.find_last_of('.'));
    std::string targetExt = extension;
    
    std::transform(fileExt.begin(), fileExt.end(), fileExt.begin(), ::tolower);
    std::transform(targetExt.begin(), targetExt.end(), targetExt.begin(), ::tolower);
    
    return fileExt == targetExt;
}

// 或者更通用的版本
bool string_utils::endsWithIgnoreCase(const std::string& str, const std::string& suffix)
 {
    if (str.length() < suffix.length()) return false;
    
    std::string strEnd = str.substr(str.length() - suffix.length());
    std::string suffixLower = suffix;
    
    std::transform(strEnd.begin(), strEnd.end(), strEnd.begin(), ::tolower);
    std::transform(suffixLower.begin(), suffixLower.end(), suffixLower.begin(), ::tolower);
    
    return strEnd == suffixLower;
}
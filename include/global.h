#ifndef GLOBAL_H
#define GLOBAL_H
#include <string>
#include <vector>

namespace Global
{
    extern std::vector<std::string> toProcessPackageFiles;
    extern std::string luaPluginDir;
    extern std::string dllPluginDir;
    extern bool verbose;
}
#endif
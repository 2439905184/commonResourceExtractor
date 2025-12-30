#ifndef LUA_PLUGIN_H
#define LUA_PLUGIN_H
#define LUA_OK 0
#include <string>
#include <vector>
#include <map>
#include <memory>
extern "C" {
    #include "lua.h"
    #include "lauxlib.h"
    #include "lualib.h"
}

struct LuaPluginInfo {
    std::string name;
    std::string version;
    std::string author;
    std::string description;
    std::vector<std::string> extensions;
    std::string script_path;
};

class LuaPluginManager {
private:
    lua_State* L;
    std::map<std::string, LuaPluginInfo> plugins;
    std::string plugin_dir;
    bool call_function(const std::string& plugin_name, 
                      const std::string& func_name,
                      const std::string& arg1 = "",
                      const std::string& arg2 = "");
    
public:
    LuaPluginInfo currentPlugin;
    LuaPluginManager();
    ~LuaPluginManager();
    
    bool initialize(const std::string& dir);
    bool load_plugin(const std::string& script_path);
    void load_all_plugins();
    void scan_plugins();
    
    // 插件操作 这3个由插件管理器处理
    bool match_file(const std::string& plugin_name, const std::string& file_path);
    bool extract_file(const std::string& plugin_name, 
                     const std::string& file_path,
                     const std::string& output_dir);
    bool extract_directory(const std::string& plugin_name,
                          const std::string& dir_path,
                          const std::string& output_dir);
    // 这三个用于指定插件的直接调用
    bool match_package_plugin(const std::string& full_path, const std::string& file_path);// 直接使用路径
    bool call_single_lua_extract_directory(const std::string& script_path,
                                        const std::string& dir_path,
                                        const std::string& output_dir);
    bool call_single_lua_extract_file(const std::string& script_path,
                                   const std::string& file_path,
                                   const std::string& output_dir);

    bool call_function_test(const char* plugin_name,const std::string& func_name);
    
    bool call_single_lua_function(const std::string& script_path,const std::string& func_name,const std::string& arg1,const std::string& arg2);
    // 插件信息
    std::vector<std::string> list_plugins() const;
    LuaPluginInfo get_plugin_info(const std::string& name) const;
    bool plugin_exists(const std::string& name) const;
    
    // Lua 辅助函数
    static void push_string(lua_State* L, const std::string& str);
    static std::string pop_string(lua_State* L);
    static void register_c_functions(lua_State* L);
};

#endif // LUA_PLUGIN_H
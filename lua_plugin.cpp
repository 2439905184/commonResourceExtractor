#include "include/cmd.h"
#include "include/lua_plugin.h"
#include <filesystem>
#include <iostream>
#include <fstream>

namespace fs = std::filesystem;

// C 函数供 Lua 调用
static int lua_print_debug(lua_State* L) {
    int n = lua_gettop(L);
    for (int i = 1; i <= n; i++) {
        if (i > 1) std::cout << " ";
        std::cout << lua_tostring(L, i);
    }
    std::cout << std::endl;
    return 0;
}

static int lua_print_error(lua_State* L) {
    int n = lua_gettop(L);
    for (int i = 1; i <= n; i++) {
        if (i > 1) std::cerr << " ";
        std::cerr << lua_tostring(L, i);
    }
    std::cerr << std::endl;
    return 0;
}

static int lua_file_exists(lua_State* L) {
    const char* path = luaL_checkstring(L, 1);
    bool exists = fs::exists(path);
    lua_pushboolean(L, exists);
    return 1;
}

static int lua_get_file_size(lua_State* L) {
    const char* path = luaL_checkstring(L, 1);
    try {
        uintmax_t size = fs::file_size(path);
        lua_pushinteger(L, static_cast<lua_Integer>(size));
    } catch (...) {
        lua_pushinteger(L, 0);
    }
    return 1;
}

void LuaPluginManager::register_c_functions(lua_State* L) {
    // 注册全局函数
    lua_register(L, "print_debug", lua_print_debug);
    lua_register(L, "print_error", lua_print_error);
    lua_register(L, "file_exists", lua_file_exists);
    lua_register(L, "get_file_size", lua_get_file_size);
    
    // 打开标准库
    luaL_openlibs(L);

    // 设置 Lua 模块搜索路径
    // std::string lua_path = "lua/?.lua;lua/?/init.lua;";
    
    // // 设置 package.path
    // lua_getglobal(L, "package");
    // lua_pushstring(L, lua_path.c_str());
    // lua_setfield(L, -2, "path");
    // lua_pop(L, 1); // 弹出 package 表
}

LuaPluginManager::LuaPluginManager() : L(nullptr) {}

LuaPluginManager::~LuaPluginManager() {
    if (L) {
        lua_close(L);
    }
}

bool LuaPluginManager::initialize(const std::string& dir) {
    plugin_dir = dir;
    
    // 创建 Lua 状态机
    L = luaL_newstate();
    if (!L) {
        std::cerr << CMD_ERROR << "无法创建 Lua 状态机" << CMD_RESET << std::endl;
        return false;
    }
    // 注册 C 函数
    register_c_functions(L);
    return true;
}
void LuaPluginManager::load_all_plugins()
{
    std::cout << CMD_DEBUG << "[debug]开始加载lua插件，目录: " << LuaPluginManager::plugin_dir << CMD_RESET << std::endl;
    scan_plugins();
}
bool LuaPluginManager::load_plugin(const std::string& script_path) {
    // 加载 Lua 脚本
    std::cout << CMD_DEBUG << "[debug] 加载 Lua 脚本: " << script_path << CMD_RESET << std::endl;
    // int load_result = luaL_loadfile(L, script_path.c_str());
    // if (load_result != LUA_OK)
    // {
    //     std::cerr << CMD_ERROR << "加载 Lua 脚本文件失败: " << script_path
    //               << "\n错误: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
    //     lua_pop(L, 1);

    //     // 恢复原始目录
    //     // fs::current_path(original_dir);
    //     return false;
    // }

    // if (luaL_dofile(L, script_path.c_str()) != LUA_OK) {
    //     std::cerr << CMD_ERROR << __FILE__ << ":" << __LINE__ << "加载 Lua 脚本失败: " << script_path 
    //               << "\n错误: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
    //     lua_pop(L, 1);
    //     return false;
    // }
    
    // 获取插件信息
    lua_getglobal(L, "PLUGIN_INFO");
    if (!lua_istable(L, -1)) {
        std::cerr << CMD_ERROR << "脚本没有定义 PLUGIN_INFO 表: " << script_path << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }
    
    LuaPluginInfo info;
    info.script_path = script_path;
    
    // 读取插件信息
    lua_getfield(L, -1, "name");
    if (lua_isstring(L, -1)) info.name = lua_tostring(L, -1);
    lua_pop(L, 1);
    
    lua_getfield(L, -1, "version");
    if (lua_isstring(L, -1)) info.version = lua_tostring(L, -1);
    lua_pop(L, 1);
    
    lua_getfield(L, -1, "author");
    if (lua_isstring(L, -1)) info.author = lua_tostring(L, -1);
    lua_pop(L, 1);
    
    lua_getfield(L, -1, "description");
    if (lua_isstring(L, -1)) info.description = lua_tostring(L, -1);
    lua_pop(L, 1);
    
    // 读取扩展名列表
    lua_getfield(L, -1, "extensions");
    if (lua_istable(L, -1)) {
        int len = lua_objlen(L, -1);  // Lua 5.1 使用 lua_objlen
        // lua_len(L, -1);
        // int len = lua_tointeger(L, -1);
        lua_pop(L, 1);
        
        for (int i = 1; i <= len; i++) {
            lua_rawgeti(L, -1, i);
            if (lua_isstring(L, -1)) {
                info.extensions.push_back(lua_tostring(L, -1));
            }
            lua_pop(L, 1);
        }
    }
    lua_pop(L, 2); // 弹出 extensions 和 PLUGIN_INFO
    
    // 验证必要信息
    if (info.name.empty()) {
        std::cerr << CMD_ERROR << "Lua 插件缺少名称: " << script_path << CMD_RESET << std::endl;
        return false;
    }
    
    // 注册插件
    plugins[info.name] = info;
    
    std::cout << CMD_DEBUG << "加载 Lua 插件: " << info.name 
              << " v" << info.version << CMD_RESET << std::endl;
    
    currentPlugin = info;
    return true;
}

void LuaPluginManager::scan_plugins() {
    if (!fs::exists(plugin_dir)) {
        return;
    }
    
    for (const auto& entry : fs::directory_iterator(plugin_dir)) {
        if (entry.is_regular_file() && entry.path().extension() == ".lua") {
            load_plugin(entry.path().string());
        }
    }
}
bool LuaPluginManager::call_function_test(const char* full_path,const std::string& func_name)
{
    // 重新加载脚本确保最新
    // if (luaL_dofile(L,full_path)!= LUA_OK)
    // {
    //     std::cerr << CMD_ERROR << __FILE__ << ":" << __LINE__ << "重新加载 Lua 脚本失败: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
    //     lua_pop(L, 1);
    //     return false;
    // }
    int load_result = luaL_loadfile(L,full_path);
    if (load_result != LUA_OK) {
        std::cerr << CMD_ERROR << "加载/编译 Lua 脚本失败: " << full_path 
                  << "\n错误码: " << load_result 
                  << "\n错误信息: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
        lua_pop(L, 1);  // 弹出错误信息
        return false;
    }
    int exec_result = lua_pcall(L, 0, 0, 0);
    if (exec_result != LUA_OK) {
        std::cerr << CMD_ERROR << "执行 Lua 脚本失败: " << full_path 
                  << "\n错误码: " << exec_result 
                  << "\n错误信息: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
        lua_pop(L, 1);  // 弹出错误信息
        return false;
    }
    std::cout << CMD_DEBUG << "[debug] Lua 脚本加载/编译成功" << CMD_RESET << std::endl;
    // 调用函数
    lua_getglobal(L, func_name.c_str());
    if (!lua_isfunction(L, -1)) {
        std::cerr << CMD_ERROR << __FILE__ << ":" <<__LINE__<< "Lua 函数不存在: " << func_name << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }
    
    
    // 调用函数（0个参数，1个返回值）
    if (lua_pcall(L, 0, 1, 0) != LUA_OK) {
        std::cerr << CMD_ERROR << "调用 Lua 函数失败: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }
    
    // 获取返回值
    if (!lua_isboolean(L, -1)) {
        std::cerr << CMD_ERROR << "Lua 函数没有返回布尔值" << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }
    
    bool result = lua_toboolean(L, -1);
    lua_pop(L, 1);
    
    return result;
}
// --plugin指定单个lua插件脚本调用的函数
bool LuaPluginManager::call_single_lua_function(const std::string& script_path,const std::string& func_name,const std::string& arg1,const std::string& arg2)
{
    int load_result = luaL_loadfile(L,script_path.c_str());
    if (load_result != LUA_OK) {
        std::cerr << CMD_ERROR << "加载/编译 Lua 脚本失败: " << script_path 
                  << "\n错误码: " << load_result 
                  << "\n错误信息: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
        lua_pop(L, 1);  // 弹出错误信息
        return false;
    }
    int exec_result = lua_pcall(L, 0, 0, 0);
    if (exec_result != LUA_OK) {
        std::cerr << CMD_ERROR << "执行 Lua 脚本失败: " << script_path 
                  << "\n错误码: " << exec_result 
                  << "\n错误信息: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
        lua_pop(L, 1);  // 弹出错误信息
        return false;
    }
    std::cout << CMD_DEBUG << "[debug] Lua 脚本加载/编译成功" << CMD_RESET << std::endl;
    // 调用函数
    lua_getglobal(L, func_name.c_str());
    if (!lua_isfunction(L, -1)) {
        std::cerr << CMD_ERROR << __FILE__ << ":" <<__LINE__<< "Lua 函数不存在: " << func_name << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }
    
     // 压入参数
    lua_pushstring(L, arg1.c_str());
    lua_pushstring(L, arg2.c_str());
    // 调用函数（0个参数，1个返回值）
    if (lua_pcall(L, 2, 1, 0) != LUA_OK) {
        std::cerr << CMD_ERROR << "调用 Lua 函数失败: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }
    
    // 获取返回值
    if (!lua_isboolean(L, -1)) {
        std::cerr << CMD_ERROR << "Lua 函数没有返回布尔值" << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }
    
    bool result = lua_toboolean(L, -1);
    lua_pop(L, 1);
    
    return result;
}
bool LuaPluginManager::call_function(const std::string& plugin_name,
                                    const std::string& func_name,
                                    const std::string& arg1,
                                    const std::string& arg2) {
    auto it = plugins.find(plugin_name);
    if (it == plugins.end()) {
        std::cerr << CMD_ERROR << __FILE__ << __LINE__ << "Lua 插件不存在: " << plugin_name << CMD_RESET << std::endl;
        return false;
    }
    
    // 重新加载脚本确保最新
    if (luaL_dofile(L, it->second.script_path.c_str()) != LUA_OK) {
        std::cerr << CMD_ERROR << __FILE__ << ":" << __LINE__ << "重新加载 Lua 脚本失败: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }
    
    // 调用函数
    lua_getglobal(L, func_name.c_str());
    if (!lua_isfunction(L, -1)) {
        std::cerr << CMD_ERROR << __FILE__ << __LINE__ << "Lua 函数不存在: " << func_name << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }
    
    // 压入参数
    lua_pushstring(L, arg1.c_str());
    lua_pushstring(L, arg2.c_str());
    
    // 调用函数（2个参数，1个返回值）
    if (lua_pcall(L, 2, 1, 0) != LUA_OK) {
        std::cerr << CMD_ERROR << __FILE__ << __LINE__ <<"调用 Lua 函数失败: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }
    
    // 获取返回值
    if (!lua_isboolean(L, -1)) {
        std::cerr << CMD_ERROR << __FILE__ << __LINE__ <<  "Lua 函数没有返回布尔值" << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }
    
    bool result = lua_toboolean(L, -1);
    lua_pop(L, 1);
    
    return result;
}

bool LuaPluginManager::match_file(const std::string& plugin_name, const std::string& file_path) 
{
    //return call_function(plugin_name, "match_file", file_path);
    auto it = plugins.find(plugin_name);
    if (it == plugins.end())
    {
        std::cerr << CMD_ERROR << "Lua 插件不存在: " << plugin_name << CMD_RESET << std::endl;
        return false;
    }

    // 重新加载脚本确保最新
    int result = luaL_dofile(L, plugin_name.c_str());
    if (result!= LUA_OK)
    {
        std::cerr << CMD_ERROR << __FILE__ <<__LINE__ << "重新加载 Lua 脚本失败: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
        // 获取详细的错误信息
        const char* error_msg = lua_tostring(L, -1);
        std::cerr << CMD_ERROR << "加载Lua脚本失败 (错误码: " << result << ")" << std::endl;
        std::cerr << "错误信息: " << error_msg << std::endl;
        std::cerr << "脚本路径: " << plugin_name << CMD_RESET << std::endl;
        
        // 打印栈信息
        std::cerr << CMD_DEBUG << "Lua栈信息:" << CMD_RESET << std::endl;
        int top = lua_gettop(L);
        for (int i = 1; i <= top; i++) {
            int type = lua_type(L, i);
            const char* type_name = lua_typename(L, type);
            std::cerr << "  位置 " << i << ": " << type_name;
            if (type == LUA_TSTRING) {
                std::cerr << " = \"" << lua_tostring(L, i) << "\"";
            }
            std::cerr << std::endl;
        }
        lua_pop(L, 1);
        return false;
    }

    // 调用match_file函数
    lua_getglobal(L, "match_file");
    if (!lua_isfunction(L, -1))
    {
        std::cerr << CMD_ERROR <<__FILE__ <<__LINE__ <<"Lua match_file 函数不存在" << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }

    // 压入1个参数
    lua_pushstring(L, file_path.c_str());

    // 调用函数（1个参数，1个返回值）
    if (lua_pcall(L, 1, 1, 0) != LUA_OK)
    {
        std::cerr << CMD_ERROR << __FILE__ <<__LINE__ <<"调用 Lua match_file 函数失败: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }

    // 获取返回值
    if (!lua_isboolean(L, -1))
    {
        std::cerr << CMD_ERROR << __FILE__ <<__LINE__ << "Lua match_file 函数没有返回布尔值" << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }

    bool lua_return = lua_toboolean(L, -1);
    lua_pop(L, 1);

    return lua_return;
}
// 直接使用路径
bool LuaPluginManager::match_file2(const std::string& full_path, const std::string& file_path) 
{
    // 重新加载脚本确保最新
    std::cout << CMD_DEBUG << "[debug] match_file2 开始" << CMD_RESET << std::endl;
    std::cout << CMD_DEBUG << "[debug] 脚本路径: " << full_path << CMD_RESET << std::endl;
    std::cout << CMD_DEBUG << "[debug] 文件路径: " << file_path << CMD_RESET << std::endl;
    
    // 检查文件是否存在
    if (!fs::exists(full_path)) {
        std::cerr << CMD_ERROR << "Lua脚本文件不存在: " << full_path << CMD_RESET << std::endl;
        return false;
    }
    
    // 清理Lua栈
    lua_settop(L, 0);
    int load_result = luaL_loadfile(L,full_path.c_str());
    if (load_result != LUA_OK) {
        std::cerr << CMD_ERROR << "加载/编译 Lua 脚本失败: " << full_path 
                  << "\n错误码: " << load_result 
                  << "\n错误信息: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
        lua_pop(L, 1);  // 弹出错误信息
        return false;
    }
    int exec_result = lua_pcall(L, 0, 0, 0);
    if (exec_result != LUA_OK) {
        std::cerr << CMD_ERROR << "执行 Lua 脚本失败: " << full_path 
                  << "\n错误码: " << exec_result 
                  << "\n错误信息: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
        lua_pop(L, 1);  // 弹出错误信息
        return false;
    }
    std::cout << CMD_DEBUG << "[debug] Lua 脚本加载/编译成功" << CMD_RESET << std::endl;
    // if (luaL_dofile(L, full_path.c_str())!= LUA_OK)
    // {
    //     std::cerr << CMD_ERROR << __FILE__ << ":" << __LINE__ << "重新加载 Lua 脚本失败: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
    //     // 获取详细的错误信息
    //     const char* error_msg = lua_tostring(L, -1);
    //     // std::cerr << CMD_ERROR << "加载Lua脚本失败 (错误码: " << result << ")" << std::endl;
    //     std::cerr << "错误信息: " << error_msg << std::endl;
    //     std::cerr << "脚本路径: " << full_path << CMD_RESET << std::endl;
        
    //     // 打印栈信息
    //     std::cerr << CMD_DEBUG << "Lua栈信息:" << CMD_RESET << std::endl;
    //     int top = lua_gettop(L);
    //     for (int i = 1; i <= top; i++) {
    //         int type = lua_type(L, i);
    //         const char* type_name = lua_typename(L, type);
    //         std::cerr << "  位置 " << i << ": " << type_name;
    //         if (type == LUA_TSTRING) {
    //             std::cerr << " = \"" << lua_tostring(L, i) << "\"";
    //         }
    //         std::cerr << std::endl;
    //     }
    //     lua_pop(L, 1);
    //     return false;
    // }

    // 调用match_file函数
    lua_getglobal(L, "match_file");
    if (!lua_isfunction(L, -1))
    {
        std::cerr << CMD_ERROR <<__FILE__ <<__LINE__ <<"Lua match_file 函数不存在" << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }

    // 压入1个参数
    lua_pushstring(L, file_path.c_str());

    // 调用函数（1个参数，1个返回值）
    if (lua_pcall(L, 1, 1, 0) != LUA_OK)
    {
        std::cerr << CMD_ERROR << __FILE__ <<__LINE__ <<"调用 Lua match_file 函数失败: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }

    // 获取返回值
    if (!lua_isboolean(L, -1))
    {
        std::cerr << CMD_ERROR << __FILE__ <<__LINE__ << "Lua match_file 函数没有返回布尔值" << CMD_RESET << std::endl;
        lua_pop(L, 1);
        return false;
    }

    bool lua_return = lua_toboolean(L, -1);
    lua_pop(L, 1);

    return lua_return;
}

bool LuaPluginManager::extract_file(const std::string& plugin_name,
                                   const std::string& file_path,
                                   const std::string& output_dir) {
    return call_function(plugin_name, "extract_file", file_path, output_dir);
}
bool LuaPluginManager::call_single_lua_extract_file(const std::string& script_path,
                                   const std::string& file_path,
                                   const std::string& output_dir) {
    return call_single_lua_function(script_path, "extract_file", file_path, output_dir);
}


bool LuaPluginManager::extract_directory(const std::string& plugin_name,
                                        const std::string& dir_path,
                                        const std::string& output_dir) {
    return call_function(plugin_name, "extract_directory", dir_path, output_dir);
}
bool LuaPluginManager::call_single_lua_extract_directory(const std::string& script_path,
                                        const std::string& dir_path,
                                        const std::string& output_dir) {
    return call_single_lua_function(script_path, "extract_directory", dir_path, output_dir);
}


std::vector<std::string> LuaPluginManager::list_plugins() const {
    std::vector<std::string> names;
    for (const auto& pair : plugins) {
        names.push_back(pair.first);
    }
    return names;
}

LuaPluginInfo LuaPluginManager::get_plugin_info(const std::string& name) const {
    auto it = plugins.find(name);
    if (it != plugins.end()) {
        return it->second;
    }
    return LuaPluginInfo{};
}

bool LuaPluginManager::plugin_exists(const std::string& name) const {
    return plugins.find(name) != plugins.end();
}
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
void setup_lua_paths(lua_State* L) {
    // 设置 package.cpath 让 Lua 能找到 DLL
    std::string cpath = "./?.dll;./lib/?.dll;./bin/?.dll;";
    lua_getglobal(L, "package");
    lua_pushstring(L, cpath.c_str());
    lua_setfield(L, -2, "cpath");
    lua_pop(L, 1); // 弹出 package 表
    std::cout << CMD_DEBUG << "[debug] 已设置 package.cpath: " << cpath << CMD_RESET << std::endl;
}
bool load_binary_parser_dll(lua_State* L, const std::string& dll_path) 
{
    std::cout << CMD_DEBUG << "[debug] 开始加载 DLL: " << dll_path << CMD_RESET << std::endl;
    if (!fs::exists(dll_path)) {
        std::cerr << CMD_ERROR << "DLL 文件不存在: " << dll_path << CMD_RESET << std::endl;
        
        // 尝试在常见位置查找
        std::vector<std::string> possible_paths = {
            "./binary_parser.dll",
            "./bin/binary_parser.dll",
            "./lib/binary_parser.dll",
            "./libs/binary_parser.dll"
        };
        
        for (const auto& path : possible_paths) {
            std::cout << CMD_DEBUG << "[debug] 尝试: " << path << CMD_RESET << std::endl;
            if (fs::exists(path)) {
                std::cout << CMD_DEBUG << "[debug] 找到 DLL: " << path << CMD_RESET << std::endl;
                return load_binary_parser_dll(L, path); // 递归调用
            }
        }
        return false;
    }
    // 记录文件大小
    try {
        auto size = fs::file_size(dll_path);
        std::cout << CMD_DEBUG << "[debug] DLL 文件大小: " << size << " 字节" << CMD_RESET << std::endl;
    } catch (...) {
        std::cout << CMD_DEBUG << "[debug] 无法获取 DLL 文件大小" << CMD_RESET << std::endl;
    }
    
    // 使用 package.loadlib 加载 DLL 并注册模块
    lua_getglobal(L, "package");
    lua_getfield(L, -1, "loadlib");
    if (!lua_isfunction(L, -1)) {
        std::cerr << CMD_ERROR << "package.loadlib 不存在或不是函数" << CMD_RESET << std::endl;
        lua_pop(L, 2); // 弹出 loadlib 和 package
        return false;
    }
    
    // 压入 DLL 路径和函数名
    lua_pushstring(L, dll_path.c_str());
    lua_pushstring(L, "luaopen_binary_parser");
    
    // 调用 package.loadlib(dll_path, "luaopen_binary_parser")
    if (lua_pcall(L, 2, 1, 0) != 0) {  // 只返回加载函数，不直接执行
        std::cerr << CMD_ERROR << "package.loadlib 调用失败: " 
                  << lua_tostring(L, -1) << CMD_RESET << std::endl;
        lua_pop(L, 1); // 弹出错误信息
        return false;
    }
    
    // 检查是否返回了函数
    if (!lua_isfunction(L, -1)) {
        std::cerr << CMD_ERROR << "loadlib 没有返回函数，而是返回了: " 
                  << lua_typename(L, lua_type(L, -1)) << CMD_RESET << std::endl;
        const char* error_msg = lua_tostring(L, -1);
        if (error_msg) {
            std::cerr << CMD_ERROR << "错误信息: " << error_msg << CMD_RESET << std::endl;
        }
        lua_pop(L, 1);
        return false;
    }
    
    // 现在调用加载函数
    if (lua_pcall(L, 0, 1, 0) != 0) {  // 执行加载函数，返回模块表
        std::cerr << CMD_ERROR << "执行加载函数失败: " 
                  << lua_tostring(L, -1) << CMD_RESET << std::endl;
        lua_pop(L, 1); // 弹出错误信息
        return false;
    }
    
    // 现在栈顶是模块表，将其设置为 "binary_parser" 全局变量
    lua_setglobal(L, "binary_parser");
    std::cout << CMD_DEBUG << "[debug] 成功加载 binary_parser DLL 模块" << CMD_RESET << std::endl;
    
    return true;
}
//更优化的版本（增强错误处理和调试信息）：
/*
bool load_binary_parser_dll(lua_State* L, const std::string& dll_path) {
    std::cout << CMD_DEBUG << "[debug] 开始加载 DLL: " << dll_path << CMD_RESET << std::endl;
    
    // 记录初始栈大小，便于调试
    int start_stack = lua_gettop(L);
    
    // 方法1A: 使用 package.loadlib 直接加载
    lua_getglobal(L, "package");
    if (!lua_istable(L, -1)) {
        std::cerr << CMD_ERROR << "全局变量 package 不是表" << CMD_RESET << std::endl;
        lua_pop(L, 1); // 弹出 package
        return false;
    }
    
    lua_getfield(L, -1, "loadlib");
    
    if (!lua_iscfunction(L, -1)) {
        std::cerr << CMD_ERROR << "package.loadlib 不是 C 函数" << CMD_RESET << std::endl;
        lua_pop(L, 2); // 弹出 loadlib 和 package
        return false;
    }
    
    // 压入 DLL 路径和函数名
    lua_pushstring(L, dll_path.c_str());
    lua_pushstring(L, "luaopen_binary_parser");
    
    // 调用 package.loadlib(dll_path, "luaopen_binary_parser")
    if (lua_pcall(L, 2, 2, 0) != LUA_OK) {
        std::cerr << CMD_ERROR << "package.loadlib 调用失败: " 
                  << lua_tostring(L, -1) << CMD_RESET << std::endl;
        lua_pop(L, 1); // 弹出错误信息
        lua_pop(L, 2); // 弹出 loadlib 和 package
        return false;
    }
    
    // loadlib 返回两个值: 函数和错误信息
    // 栈顶: -1 = 错误信息, -2 = 加载器函数
    
    if (lua_iscfunction(L, -2)) {
        // 成功获取到加载器函数
        // 调用加载器函数来注册模块
        if (lua_pcall(L, 0, 1, 0) != LUA_OK) {
            std::cerr << CMD_ERROR << "调用 luaopen_binary_parser 失败: " 
                      << lua_tostring(L, -1) << CMD_RESET << std::endl;
            lua_pop(L, 1); // 弹出错误信息
            lua_pop(L, 3); // 弹出错误信息、加载器函数、package
            return false;
        }
        
        // 成功! 栈顶是模块表
        // 将其设为全局变量 "binary_parser"
        lua_setglobal(L, "binary_parser");
        std::cout << CMD_DEBUG << "[debug] 成功加载 binary_parser DLL 模块" << CMD_RESET << std::endl;
        
        // 清理栈: 弹出 nil (错误信息) 和加载器函数
        lua_pop(L, 2);
        
        // 最后弹出 package 表
        lua_pop(L, 1);
        
        // 验证栈平衡
        int end_stack = lua_gettop(L);
        if (end_stack != start_stack) {
            std::cout << CMD_DEBUG << "[debug] 栈不平衡: 开始=" << start_stack 
                      << ", 结束=" << end_stack << CMD_RESET << std::endl;
        }
        
        return true;
    } else {
        // 加载失败
        const char* error_msg = lua_tostring(L, -1);
        if (!error_msg) error_msg = "未知错误";
        
        std::cerr << CMD_ERROR << "无法从 DLL 获取 luaopen_binary_parser 函数: " 
                  << error_msg << CMD_RESET << std::endl;
        
        // 清理栈
        lua_pop(L, 4); // 弹出错误信息、nil、loadlib、package
        
        return false;
    }
}
*/
void LuaPluginManager::register_c_functions(lua_State* L) {
    // 注册全局函数
    lua_register(L, "print_debug", lua_print_debug);
    lua_register(L, "print_error", lua_print_error);
    lua_register(L, "file_exists", lua_file_exists);
    lua_register(L, "get_file_size", lua_get_file_size);
    
    // 打开标准库
    luaL_openlibs(L);
    char buffer[1024];
    GetCurrentDirectoryA(sizeof(buffer), buffer);
    std::cout << CMD_DEBUG << "[debug] 当前工作目录: " << buffer << CMD_RESET << std::endl;
    
    // 先加载binary_parser模块
    if (!load_binary_parser_dll(L, "binary_parser.dll")) {
        std::cout << CMD_ERROR << "[debug] 无法加载 binary_parser.dll，尝试其他路径..." << CMD_RESET << std::endl;
        if (!load_binary_parser_dll(L, "./bin/binary_parser.dll")) {
            std::cout << CMD_ERROR << "[debug] 无法在 ./bin/ 目录下找到 binary_parser.dll" << CMD_RESET << std::endl;
        }
    }
    
    setup_lua_paths(L);
    
    // 将binary_parser模块添加到package.preload中，以便require可以找到它
    lua_getglobal(L, "package");
    lua_getfield(L, -1, "preload");
    lua_getglobal(L, "binary_parser");
    if (!lua_isnil(L, -1)) {
        lua_setfield(L, -2, "binary_parser");  // preload["binary_parser"] = binary_parser
        std::cout << CMD_DEBUG << "[debug] binary_parser 已注册到 package.preload" << CMD_RESET << std::endl;
    } else {
        std::cout << CMD_ERROR << "[debug] binary_parser 模块为nil，无法注册到preload" << CMD_RESET << std::endl;
    }
    lua_pop(L, 2); // 弹出preload和package表
    
    // 同样需要将utils模块添加到package.preload中，以便require可以找到它
    lua_getglobal(L, "package");
    lua_getfield(L, -1, "preload");
    lua_getglobal(L, "utils");
    if (!lua_isnil(L, -1)) {
        lua_setfield(L, -2, "utils");  // preload["utils"] = utils
        std::cout << CMD_DEBUG << "[debug] utils 已注册到 package.preload" << CMD_RESET << std::endl;
    } else {
        // 如果utils模块没有作为全局变量存在，我们需要手动加载它
        std::cout << CMD_DEBUG << "[debug] utils 模块不存在，尝试从文件加载" << CMD_RESET << std::endl;
        lua_pop(L, 1); // 弹出preload表
        
        // 尝试加载utils.lua文件
        if (luaL_loadfile(L, "lua/utils.lua") == LUA_OK) {
            if (lua_pcall(L, 0, 1, 0) == LUA_OK) {
                // 成功加载utils模块，现在将其添加到preload
                lua_getglobal(L, "package");
                lua_getfield(L, -1, "preload");
                lua_pushvalue(L, -3); // 复制utils模块
                lua_setfield(L, -2, "utils");  // preload["utils"] = utils
                std::cout << CMD_DEBUG << "[debug] utils 模块已从文件加载并注册到 package.preload" << CMD_RESET << std::endl;
                lua_pop(L, 2); // 弹出preload和package表
            } else {
                std::cout << CMD_ERROR << "[debug] 执行utils.lua失败: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
                lua_pop(L, 1); // 弹出错误信息
            }
        } else {
            std::cout << CMD_ERROR << "[debug] 加载utils.lua失败: " << lua_tostring(L, -1) << CMD_RESET << std::endl;
            lua_pop(L, 1); // 弹出错误信息
        }
    }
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
    // 先加载binary_parser模块
    if (!load_binary_parser_dll(L, "binary_parser.dll")) {
        std::cout << CMD_ERROR << "[debug] 无法加载 binary_parser.dll" << CMD_RESET << std::endl;
    }
    
    // 将binary_parser模块添加到package.preload中，以便require可以找到它
    lua_getglobal(L, "package");
    lua_getfield(L, -1, "preload");
    lua_getglobal(L, "binary_parser");
    if (!lua_isnil(L, -1)) {
        lua_setfield(L, -2, "binary_parser");  // preload["binary_parser"] = binary_parser
    }
    lua_pop(L, 2); // 弹出preload和package表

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
        std::cerr << CMD_ERROR << __FILE__ << ":" << __LINE__ << "->执行 Lua 脚本失败: " << script_path << CMD_RESET << std::endl;
        std::cerr << CMD_ERROR << "错误码:" << exec_result << CMD_RESET << std::endl; 
        std::cerr << CMD_ERROR << "错误信息: " << lua_tostring(L,-1) << CMD_RESET << std::endl;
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
    // 调用函数（2个参数，1个返回值）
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
bool LuaPluginManager::match_package_plugin(const std::string& full_path, const std::string& file_path) 
{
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
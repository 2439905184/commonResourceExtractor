#ifndef BINARY_PARSER_H
#define BINARY_PARSER_H

//#include <lua.hpp>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <cstdint>
#include <functional>
#include <iostream>
extern "C" {
    #include "lua.h"
    #include "lauxlib.h"
    #include "lualib.h"
}
extern "C" {
    BINARY_PARSER_API int luaopen_binary_parser(lua_State* L);
}
// 字段类型枚举
enum class FieldType {
    UINT8, INT8,
    UINT16, INT16,
    UINT32, INT32,
    UINT64, INT64,
    FLOAT, DOUBLE,
    STRING,  // 固定长度字符串
    CSTRING, // 以null结尾的字符串
    BYTES,   // 字节数组
    STRUCT,  // 嵌套结构
    ARRAY    // 数组
};

// 字段描述
struct FieldDescriptor {
    std::string name;
    FieldType type;
    size_t size;           // 对于STRING/BYTES/ARRAY
    size_t array_size;     // 数组元素个数
    std::string struct_name; // 对于STRUCT类型
    bool is_little_endian = true;
    
    // 用于计算偏移
    size_t offset = 0;
    size_t total_size = 0;
};

// 结构描述
struct StructDescriptor {
    std::string name;
    std::vector<FieldDescriptor> fields;
    size_t total_size = 0;
    
    // 计算字段偏移和总大小
    bool calculate_layout();
    
    // 获取字段描述
    const FieldDescriptor* get_field(const std::string& name) const;
};

// 二进制解析器类
class BinaryParser {
private:
    std::map<std::string, StructDescriptor> structs_;
    std::string last_error_;
    
    // 从文件读取数据
    bool read_data(void* dest, size_t size, FILE* file);
    
    // 解析单个字段
    bool parse_field(lua_State* L, const FieldDescriptor& field, FILE* file, int table_index);
    
    // 解析结构
    bool parse_struct(lua_State* L, const StructDescriptor& struct_desc, FILE* file, int table_index);
    
    // Lua辅助函数 - 不再声明为静态
    bool read_lua_field_descriptor(lua_State* L, int index, FieldDescriptor& field);
    bool read_lua_struct_descriptor(lua_State* L, int index, StructDescriptor& struct_desc);
    
public:
    BinaryParser() = default;
    ~BinaryParser() = default;
    
    // 注册结构定义（从Lua表）
    bool register_struct(lua_State* L, const std::string& name);
    
    // 解析文件
    bool parse_file(lua_State* L, const std::string& file_path, 
                    const std::string& struct_name, int result_index);
    
    // 在指定偏移处解析
    bool parse_at_offset(lua_State* L, const std::string& file_path, 
                         const std::string& struct_name, 
                         size_t offset, int result_index);
    
    // 获取错误信息
    const std::string& get_last_error() const { return last_error_; }
    
    // 计算结构大小
    size_t get_struct_size(const std::string& struct_name) const;
    
    // 静态辅助函数（这些可以安全地设为静态）
    static void push_field_value(lua_State* L, const FieldDescriptor& field, const void* data);
};
#endif // BINARY_PARSER_H
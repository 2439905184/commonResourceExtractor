#ifdef _WIN32
    #define BINARY_PARSER_API __declspec(dllexport)
#else
    #define BINARY_PARSER_API __attribute__((visibility("default")))
#endif
#include "binary_parser.h"
#include <cstring>
#include <cstdio>
#include <algorithm>
// ============ 辅助函数 ============

static uint16_t swap_uint16(uint16_t val) {
    return (val << 8) | (val >> 8);
}

static uint32_t swap_uint32(uint32_t val) {
    return ((val << 24) | ((val << 8) & 0x00FF0000) | 
            ((val >> 8) & 0x0000FF00) | (val >> 24));
}

static uint64_t swap_uint64(uint64_t val) {
    return ((val << 56) | ((val << 40) & 0x00FF000000000000ULL) |
            ((val << 24) & 0x0000FF0000000000ULL) | ((val << 8)  & 0x000000FF00000000ULL) |
            ((val >> 8)  & 0x00000000FF000000ULL) | ((val >> 24) & 0x0000000000FF0000ULL) |
            ((val >> 40) & 0x000000000000FF00ULL) | (val >> 56));
}

static float swap_float(float f) {
    uint32_t i;
    std::memcpy(&i, &f, sizeof(i));
    i = swap_uint32(i);
    std::memcpy(&f, &i, sizeof(f));
    return f;
}

static double swap_double(double d) {
    uint64_t i;
    std::memcpy(&i, &d, sizeof(i));
    i = swap_uint64(i);
    std::memcpy(&d, &i, sizeof(d));
    return d;
}

// ============ StructDescriptor 方法 ============

bool StructDescriptor::calculate_layout() {
    size_t current_offset = 0;
    total_size = 0;
    
    for (auto& field : fields) {
        field.offset = current_offset;
        
        switch (field.type) {
            case FieldType::UINT8:
            case FieldType::INT8:
                field.total_size = 1;
                break;
                
            case FieldType::UINT16:
            case FieldType::INT16:
                field.total_size = 2;
                break;
                
            case FieldType::UINT32:
            case FieldType::INT32:
            case FieldType::FLOAT:
                field.total_size = 4;
                break;
                
            case FieldType::UINT64:
            case FieldType::INT64:
            case FieldType::DOUBLE:
                field.total_size = 8;
                break;
                
            case FieldType::STRING:
            case FieldType::BYTES:
                field.total_size = field.size;
                break;
                
            case FieldType::CSTRING:
                // C字符串大小不确定，设为0表示动态
                field.total_size = 0;
                break;
                
            case FieldType::STRUCT:
                // 需要在外部计算
                field.total_size = 0;
                break;
                
            case FieldType::ARRAY:
                // 需要知道元素类型和大小
                field.total_size = 0;
                break;
        }
        
        if (field.total_size > 0) {
            current_offset += field.total_size;
        }
    }
    
    total_size = current_offset;
    return true;
}

const FieldDescriptor* StructDescriptor::get_field(const std::string& name) const {
    for (const auto& field : fields) {
        if (field.name == name) {
            return &field;
        }
    }
    return nullptr;
}

// ============ BinaryParser 私有方法 ============

bool BinaryParser::read_data(void* dest, size_t size, FILE* file) {
    if (fread(dest, 1, size, file) != size) {
        last_error_ = "读取文件数据失败";
        return false;
    }
    return true;
}

// 注意：这个方法现在是静态的
void BinaryParser::push_field_value(lua_State* L, const FieldDescriptor& field, const void* data) {
    const uint8_t* bytes = static_cast<const uint8_t*>(data);
    
    switch (field.type) {
        case FieldType::UINT8:
            lua_pushinteger(L, bytes[0]);
            break;
            
        case FieldType::INT8:
            lua_pushinteger(L, static_cast<int8_t>(bytes[0]));
            break;
            
        case FieldType::UINT16: {
            uint16_t value;
            std::memcpy(&value, data, sizeof(value));
            if (!field.is_little_endian) {
                value = swap_uint16(value);
            }
            lua_pushinteger(L, value);
            break;
        }
            
        case FieldType::INT16: {
            int16_t value;
            std::memcpy(&value, data, sizeof(value));
            if (!field.is_little_endian) {
                value = static_cast<int16_t>(swap_uint16(static_cast<uint16_t>(value)));
            }
            lua_pushinteger(L, value);
            break;
        }
            
        case FieldType::UINT32: {
            uint32_t value;
            std::memcpy(&value, data, sizeof(value));
            if (!field.is_little_endian) {
                value = swap_uint32(value);
            }
            lua_pushinteger(L, static_cast<lua_Integer>(value));
            break;
        }
            
        case FieldType::INT32: {
            int32_t value;
            std::memcpy(&value, data, sizeof(value));
            if (!field.is_little_endian) {
                value = static_cast<int32_t>(swap_uint32(static_cast<uint32_t>(value)));
            }
            lua_pushinteger(L, value);
            break;
        }
            
        case FieldType::UINT64: {
            uint64_t value;
            std::memcpy(&value, data, sizeof(value));
            if (!field.is_little_endian) {
                value = swap_uint64(value);
            }
            // 注意：Lua 5.1 可能不支持64位整数直接推入，这里转换为double
            lua_pushnumber(L, static_cast<double>(value));
            break;
        }
            
        case FieldType::INT64: {
            int64_t value;
            std::memcpy(&value, data, sizeof(value));
            if (!field.is_little_endian) {
                uint64_t uval;
                std::memcpy(&uval, &value, sizeof(uval));
                uval = swap_uint64(uval);
                std::memcpy(&value, &uval, sizeof(value));
            }
            lua_pushnumber(L, static_cast<double>(value));
            break;
        }
            
        case FieldType::FLOAT: {
            float value;
            std::memcpy(&value, data, sizeof(value));
            if (!field.is_little_endian) {
                value = swap_float(value);
            }
            lua_pushnumber(L, value);
            break;
        }
            
        case FieldType::DOUBLE: {
            double value;
            std::memcpy(&value, data, sizeof(value));
            if (!field.is_little_endian) {
                value = swap_double(value);
            }
            lua_pushnumber(L, value);
            break;
        }
            
        case FieldType::STRING: {
            std::string str(static_cast<const char*>(data), field.size);
            // 去除尾随的空字符
            size_t null_pos = str.find('\0');
            if (null_pos != std::string::npos) {
                str = str.substr(0, null_pos);
            }
            lua_pushstring(L, str.c_str());
            break;
        }
            
        case FieldType::CSTRING: {
            const char* cstr = static_cast<const char*>(data);
            lua_pushstring(L, cstr);
            break;
        }
            
        case FieldType::BYTES: {
            // 返回字符串形式的字节数据
            lua_pushlstring(L, static_cast<const char*>(data), field.size);
            break;
        }
            
        default:
            lua_pushnil(L);
            break;
    }
}

bool BinaryParser::parse_field(lua_State* L, const FieldDescriptor& field, FILE* file, int table_index) {
    // 读取字段数据
    uint8_t buffer[256]; // 临时缓冲区，足够大
    
    if (field.total_size > 0 && field.total_size <= sizeof(buffer)) {
        if (!read_data(buffer, field.total_size, file)) {
            return false;
        }
        
        // 将值压入栈
        push_field_value(L, field, buffer);
        
        // 设置到表中
        lua_setfield(L, table_index, field.name.c_str());
    } else if (field.type == FieldType::CSTRING) {
        // 读取C字符串（直到null）
        std::string str;
        char ch;
        while (true) {
            if (fread(&ch, 1, 1, file) != 1) {
                last_error_ = "读取C字符串时失败";
                return false;
            }
            if (ch == '\0') break;
            str.push_back(ch);
        }
        
        lua_pushstring(L, str.c_str());
        lua_setfield(L, table_index, field.name.c_str());
    } else if (field.type == FieldType::STRUCT) {
        // 递归解析嵌套结构
        auto it = structs_.find(field.struct_name);
        if (it == structs_.end()) {
            last_error_ = "未定义的嵌套结构: " + field.struct_name;
            return false;
        }
        
        // 创建嵌套表
        lua_newtable(L);
        int nested_table_index = lua_gettop(L);
        
        if (!parse_struct(L, it->second, file, nested_table_index)) {
            lua_pop(L, 1); // 弹出嵌套表
            return false;
        }
        
        lua_setfield(L, table_index, field.name.c_str());
    } else if (field.type == FieldType::ARRAY) {
        // 解析数组
        lua_newtable(L);
        int array_table_index = lua_gettop(L);
        
        // 这里简化处理，假设数组元素都是相同的基本类型
        // 实际应该支持嵌套结构数组
        for (size_t i = 0; i < field.array_size; i++) {
            if (!read_data(buffer, field.size, file)) {
                lua_pop(L, 1); // 弹出数组表
                return false;
            }
            
            push_field_value(L, field, buffer);
            lua_rawseti(L, array_table_index, i + 1); // Lua索引从1开始
        }
        
        lua_setfield(L, table_index, field.name.c_str());
    } else {
        last_error_ = "不支持的字段类型或大小";
        return false;
    }
    
    return true;
}

bool BinaryParser::parse_struct(lua_State* L, const StructDescriptor& struct_desc, 
                               FILE* file, int table_index) {
    // 保存当前位置
    long original_pos = ftell(file);
    if (original_pos == -1) {
        last_error_ = "获取文件位置失败";
        return false;
    }
    
    // 解析每个字段
    for (const auto& field : struct_desc.fields) {
        // 如果字段有固定偏移，跳转到该位置
        if (field.offset > 0) {
            if (fseek(file, original_pos + static_cast<long>(field.offset), SEEK_SET) != 0) {
                last_error_ = "跳转到字段偏移失败";
                return false;
            }
        }
        
        if (!parse_field(L, field, file, table_index)) {
            return false;
        }
    }
    
    return true;
}

bool BinaryParser::read_lua_field_descriptor(lua_State* L, int index, FieldDescriptor& field) {
    // 检查参数是否是表
    if (!lua_istable(L, index)) {
        last_error_ = "字段描述必须是表";
        return false;
    }
    
    // 获取字段名
    lua_getfield(L, index, "name");
    if (lua_isstring(L, -1)) {
        field.name = lua_tostring(L, -1);
    } else {
        lua_pop(L, 1);
        last_error_ = "字段缺少名称";
        return false;
    }
    lua_pop(L, 1);
    
    // 获取字段类型
    lua_getfield(L, index, "type");
    if (lua_isstring(L, -1)) {
        std::string type_str = lua_tostring(L, -1);
        
        if (type_str == "uint8") field.type = FieldType::UINT8;
        else if (type_str == "int8") field.type = FieldType::INT8;
        else if (type_str == "uint16") field.type = FieldType::UINT16;
        else if (type_str == "int16") field.type = FieldType::INT16;
        else if (type_str == "uint32") field.type = FieldType::UINT32;
        else if (type_str == "int32") field.type = FieldType::INT32;
        else if (type_str == "uint64") field.type = FieldType::UINT64;
        else if (type_str == "int64") field.type = FieldType::INT64;
        else if (type_str == "float") field.type = FieldType::FLOAT;
        else if (type_str == "double") field.type = FieldType::DOUBLE;
        else if (type_str == "string") field.type = FieldType::STRING;
        else if (type_str == "cstring") field.type = FieldType::CSTRING;
        else if (type_str == "bytes") field.type = FieldType::BYTES;
        else if (type_str == "struct") field.type = FieldType::STRUCT;
        else if (type_str == "array") field.type = FieldType::ARRAY;
        else {
            last_error_ = "未知的字段类型: " + type_str;
            lua_pop(L, 1);
            return false;
        }
    } else {
        lua_pop(L, 1);
        last_error_ = "字段缺少类型";
        return false;
    }
    lua_pop(L, 1);
    
    // 获取大小（对于STRING/BYTES/ARRAY）
    lua_getfield(L, index, "size");
    if (!lua_isnil(L, -1)) {
        field.size = static_cast<size_t>(lua_tointeger(L, -1));
    }
    lua_pop(L, 1);
    
    // 获取数组大小
    lua_getfield(L, index, "array_size");
    if (!lua_isnil(L, -1)) {
        field.array_size = static_cast<size_t>(lua_tointeger(L, -1));
    }
    lua_pop(L, 1);
    
    // 获取结构名（对于STRUCT类型）
    lua_getfield(L, index, "struct_name");
    if (lua_isstring(L, -1)) {
        field.struct_name = lua_tostring(L, -1);
    }
    lua_pop(L, 1);
    
    // 获取字节序
    lua_getfield(L, index, "endian");
    if (lua_isstring(L, -1)) {
        std::string endian = lua_tostring(L, -1);
        field.is_little_endian = (endian == "little" || endian == "le");
    }
    lua_pop(L, 1);
    
    // 获取偏移
    lua_getfield(L, index, "offset");
    if (!lua_isnil(L, -1)) {
        field.offset = static_cast<size_t>(lua_tointeger(L, -1));
    }
    lua_pop(L, 1);
    
    return !field.name.empty();
}

bool BinaryParser::read_lua_struct_descriptor(lua_State* L, int index, StructDescriptor& struct_desc) {
    // 获取结构名
    lua_getfield(L, index, "name");
    if (lua_isstring(L, -1)) {
        struct_desc.name = lua_tostring(L, -1);
    } else {
        lua_pop(L, 1);
        last_error_ = "结构定义缺少名称";
        return false;
    }
    lua_pop(L, 1);
    
    // 获取字段数组
    lua_getfield(L, index, "fields");
    if (lua_istable(L, -1)) {
        // Lua 5.1 兼容性：使用 lua_objlen 而不是 luaL_len
        int fields_len = lua_objlen(L, -1);
        
        for (int i = 1; i <= fields_len; i++) {
            lua_rawgeti(L, -1, i);
            
            FieldDescriptor field;
            if (read_lua_field_descriptor(L, lua_gettop(L), field)) {
                struct_desc.fields.push_back(field);
            } else {
                lua_pop(L, 2); // 弹出字段表和fields表
                return false;
            }
            
            lua_pop(L, 1); // 弹出字段表
        }
    } else {
        lua_pop(L, 1);
        last_error_ = "结构定义缺少fields字段";
        return false;
    }
    lua_pop(L, 1); // 弹出fields表
    
    if (struct_desc.name.empty()) {
        last_error_ = "结构定义缺少名称";
        return false;
    }
    
    // 计算布局
    return struct_desc.calculate_layout();
}

// ============ BinaryParser 公有方法 ============

bool BinaryParser::register_struct(lua_State* L, const std::string& name) {
    // 从栈顶获取结构定义表
    StructDescriptor struct_desc;
    if (!read_lua_struct_descriptor(L, -1, struct_desc)) {
        return false;
    }
    
    structs_[name] = std::move(struct_desc);
    return true;
}

bool BinaryParser::parse_file(lua_State* L, const std::string& file_path, 
                             const std::string& struct_name, int result_index) {
    // 打开文件
    FILE* file = fopen(file_path.c_str(), "rb");
    if (!file) {
        last_error_ = "无法打开文件: " + file_path;
        return false;
    }
    
    // 查找结构定义
    auto it = structs_.find(struct_name);
    if (it == structs_.end()) {
        fclose(file);
        last_error_ = "未定义的结构: " + struct_name;
        return false;
    }
    
    // 解析结构
    bool success = parse_struct(L, it->second, file, result_index);
    
    fclose(file);
    return success;
}

bool BinaryParser::parse_at_offset(lua_State* L, const std::string& file_path, 
                                  const std::string& struct_name, 
                                  size_t offset, int result_index) {
    FILE* file = fopen(file_path.c_str(), "rb");
    if (!file) {
        last_error_ = "无法打开文件: " + file_path;
        return false;
    }
    
    // 跳转到偏移
    if (fseek(file, static_cast<long>(offset), SEEK_SET) != 0) {
        fclose(file);
        last_error_ = "跳转到偏移失败: " + std::to_string(offset);
        return false;
    }
    
    auto it = structs_.find(struct_name);
    if (it == structs_.end()) {
        fclose(file);
        last_error_ = "未定义的结构: " + struct_name;
        return false;
    }
    
    bool success = parse_struct(L, it->second, file, result_index);
    
    fclose(file);
    return success;
}

size_t BinaryParser::get_struct_size(const std::string& struct_name) const {
    auto it = structs_.find(struct_name);
    if (it != structs_.end()) {
        return it->second.total_size;
    }
    return 0;
}

// ============ Lua接口函数 ============

// 获取BinaryParser实例（从注册表）
static BinaryParser* get_binary_parser(lua_State* L) {
    lua_getfield(L, LUA_REGISTRYINDEX, "BINARY_PARSER");
    BinaryParser* parser = static_cast<BinaryParser*>(lua_touserdata(L, -1));
    lua_pop(L, 1);
    return parser;
}

// binary_parser.register_struct(name, struct_def)
static int lua_register_struct(lua_State* L) {
    const char* name = luaL_checkstring(L, 1);
    
    BinaryParser* parser = get_binary_parser(L);
    if (!parser) {
        lua_pushboolean(L, false);
        lua_pushstring(L, "二进制解析器未初始化");
        return 2;
    }
    
    if (parser->register_struct(L, name)) {
        lua_pushboolean(L, true);
        return 1;
    } else {
        lua_pushboolean(L, false);
        lua_pushstring(L, parser->get_last_error().c_str());
        return 2;
    }
}

// binary_parser.parse_file(file_path, struct_name)
static int lua_parse_file(lua_State* L) {
    const char* file_path = luaL_checkstring(L, 1);
    const char* struct_name = luaL_checkstring(L, 2);
    
    BinaryParser* parser = get_binary_parser(L);
    if (!parser) {
        lua_pushnil(L);
        lua_pushstring(L, "二进制解析器未初始化");
        return 2;
    }
    
    // 创建结果表
    lua_newtable(L);
    int table_index = lua_gettop(L);
    
    if (parser->parse_file(L, file_path, struct_name, table_index)) {
        // 成功，返回表
        return 1;
    } else {
        lua_pop(L, 1); // 弹出表
        lua_pushnil(L);
        lua_pushstring(L, parser->get_last_error().c_str());
        return 2;
    }
}

// binary_parser.parse_at_offset(file_path, struct_name, offset)
static int lua_parse_at_offset(lua_State* L) {
    const char* file_path = luaL_checkstring(L, 1);
    const char* struct_name = luaL_checkstring(L, 2);
    lua_Integer offset = luaL_checkinteger(L, 3);
    
    BinaryParser* parser = get_binary_parser(L);
    if (!parser) {
        lua_pushnil(L);
        lua_pushstring(L, "二进制解析器未初始化");
        return 2;
    }
    
    lua_newtable(L);
    int table_index = lua_gettop(L);
    
    if (parser->parse_at_offset(L, file_path, struct_name, 
                               static_cast<size_t>(offset), table_index)) {
        return 1;
    } else {
        lua_pop(L, 1);
        lua_pushnil(L);
        lua_pushstring(L, parser->get_last_error().c_str());
        return 2;
    }
}

// binary_parser.get_struct_size(struct_name)
static int lua_get_struct_size(lua_State* L) {
    const char* struct_name = luaL_checkstring(L, 1);
    
    BinaryParser* parser = get_binary_parser(L);
    if (!parser) {
        lua_pushnil(L);
        lua_pushstring(L, "二进制解析器未初始化");
        return 2;
    }
    
    size_t size = parser->get_struct_size(struct_name);
    lua_pushinteger(L, static_cast<lua_Integer>(size));
    return 1;
}

typedef char buffer;
// 适用于灵活场景的读取解析（即lua自定义标准c/cpp数据类型，然后输入数据个数，获得二进制数据并返回）
static int lua_get_bytes(lua_State* L)
{
    const char* file_path = luaL_checkstring(L, 1);
    const char* data_type = luaL_checkstring(L, 2);
    lua_Integer number = luaL_checkinteger(L, 3);
    
    FILE* file = fopen(file_path, "rb");
    if (!file) {
        lua_pushnil(L);
        lua_pushstring(L, "无法打开文件");
        return 2; // 返回两个值：nil和错误信息
    }
    
    char* buffer = nullptr;
    size_t buffer_size = 0;
    size_t element_size = 0;
    
    if(strcmp(data_type,"bytes")==0)
    {
        buffer_size = number;
        element_size = 1;
        buffer = (char*)malloc(buffer_size);
        if(fread(buffer, 1, buffer_size, file) != buffer_size) {
            free(buffer);
            fclose(file);
            lua_pushnil(L);
            lua_pushstring(L, "读取字节失败");
            return 2;
        }
    }
    else if (strcmp(data_type,"uint8")==0)
    {
        buffer_size = number * sizeof(uint8_t);
        element_size = sizeof(uint8_t);
        buffer = (char*)malloc(buffer_size);
        if(fread(buffer, sizeof(uint8_t), number, file) != number) {
            free(buffer);
            fclose(file);
            lua_pushnil(L);
            lua_pushstring(L, "读取uint8失败");
            return 2;
        }
    }
    else if (strcmp(data_type,"uint16")==0)
    {
        buffer_size = number * sizeof(uint16_t);
        element_size = sizeof(uint16_t);
        buffer = (char*)malloc(buffer_size);
        if(fread(buffer, sizeof(uint16_t), number, file) != number) {
            free(buffer);
            fclose(file);
            lua_pushnil(L);
            lua_pushstring(L, "读取uint16失败");
            return 2;
        }
    }
    else if (strcmp(data_type,"uint32")==0)
    {
        buffer_size = number * sizeof(uint32_t);
        element_size = sizeof(uint32_t);
        buffer = (char*)malloc(buffer_size);
        if(fread(buffer, sizeof(uint32_t), number, file) != number) {
            free(buffer);
            fclose(file);
            lua_pushnil(L);
            lua_pushstring(L, "读取uint32失败");
            return 2;
        }
    }
    else if (strcmp(data_type,"uint64")==0)
    {
        buffer_size = number * sizeof(uint64_t);
        element_size = sizeof(uint64_t);
        buffer = (char*)malloc(buffer_size);
        if(fread(buffer, sizeof(uint64_t), number, file) != number) {
            free(buffer);
            fclose(file);
            lua_pushnil(L);
            lua_pushstring(L, "读取uint64失败");
            return 2;
        }
    }
    else
    {
        fclose(file);
        lua_pushnil(L);
        lua_pushstring(L, "不支持的数据类型");
        return 2;
    }
    
    // 将二进制数据作为字符串返回给Lua
    lua_pushlstring(L, buffer, buffer_size);
    free(buffer);
    fclose(file);
    return 1; // 返回读取的数据
}

// Lua辅助函数：在指定位置读取二进制数据
static int lua_read_at_offset(lua_State* L)
{
    const char* file_path = luaL_checkstring(L, 1);
    const char* data_type = luaL_checkstring(L, 2);
    lua_Integer number = luaL_checkinteger(L, 3);
    lua_Integer offset = luaL_checkinteger(L, 4);
    
    FILE* file = fopen(file_path, "rb");
    if (!file) {
        lua_pushnil(L);
        lua_pushstring(L, "无法打开文件");
        return 2;
    }
    
    // 跳转到指定偏移
    if(fseek(file, offset, SEEK_SET) != 0) {
        fclose(file);
        lua_pushnil(L);
        lua_pushstring(L, "跳转到指定偏移失败");
        return 2;
    }
    
    char* buffer = nullptr;
    size_t buffer_size = 0;
    size_t element_size = 0;
    
    if(strcmp(data_type,"bytes")==0)
    {
        buffer_size = number;
        element_size = 1;
        buffer = (char*)malloc(buffer_size);
        if(fread(buffer, 1, buffer_size, file) != buffer_size) {
            free(buffer);
            fclose(file);
            lua_pushnil(L);
            lua_pushstring(L, "读取字节失败");
            return 2;
        }
    }
    else if (strcmp(data_type,"uint8")==0)
    {
        buffer_size = number * sizeof(uint8_t);
        element_size = sizeof(uint8_t);
        buffer = (char*)malloc(buffer_size);
        if(fread(buffer, sizeof(uint8_t), number, file) != number) {
            free(buffer);
            fclose(file);
            lua_pushnil(L);
            lua_pushstring(L, "读取uint8失败");
            return 2;
        }
    }
    else if (strcmp(data_type,"uint16")==0)
    {
        buffer_size = number * sizeof(uint16_t);
        element_size = sizeof(uint16_t);
        buffer = (char*)malloc(buffer_size);
        if(fread(buffer, sizeof(uint16_t), number, file) != number) {
            free(buffer);
            fclose(file);
            lua_pushnil(L);
            lua_pushstring(L, "读取uint16失败");
            return 2;
        }
    }
    else if (strcmp(data_type,"uint32")==0)
    {
        buffer_size = number * sizeof(uint32_t);
        element_size = sizeof(uint32_t);
        buffer = (char*)malloc(buffer_size);
        if(fread(buffer, sizeof(uint32_t), number, file) != number) {
            free(buffer);
            fclose(file);
            lua_pushnil(L);
            lua_pushstring(L, "读取uint32失败");
            return 2;
        }
    }
    else if (strcmp(data_type,"uint64")==0)
    {
        buffer_size = number * sizeof(uint64_t);
        element_size = sizeof(uint64_t);
        buffer = (char*)malloc(buffer_size);
        if(fread(buffer, sizeof(uint64_t), number, file) != number) {
            free(buffer);
            fclose(file);
            lua_pushnil(L);
            lua_pushstring(L, "读取uint64失败");
            return 2;
        }
    }
    else
    {
        fclose(file);
        lua_pushnil(L);
        lua_pushstring(L, "不支持的数据类型");
        return 2;
    }
    
    // 将二进制数据作为字符串返回给Lua
    lua_pushlstring(L, buffer, buffer_size);
    free(buffer);
    fclose(file);
    return 1;
}

// 用于在指定位置写入数据（如果需要）
void lua_fseek(lua_State* L)
{
    const char* file_path = luaL_checkstring(L, 1);
    lua_Integer offset = luaL_checkinteger(L, 2);
    const char* mode = luaL_optstring(L, 3, "set"); // 默认为set模式
    
    FILE* file = fopen(file_path, "r+b"); // 以读写模式打开
    if (!file) {
        lua_pushboolean(L, 0);
        lua_pushstring(L, "无法打开文件");
        return;
    }
    
    int whence;
    if (strcmp(mode, "set") == 0) {
        whence = SEEK_SET;
    } else if (strcmp(mode, "cur") == 0) {
        whence = SEEK_CUR;
    } else if (strcmp(mode, "end") == 0) {
        whence = SEEK_END;
    } else {
        fclose(file);
        lua_pushboolean(L, 0);
        lua_pushstring(L, "无效的定位模式，应为 'set', 'cur', 或 'end'");
        return;
    }
    
    if (fseek(file, offset, whence) != 0) {
        fclose(file);
        lua_pushboolean(L, 0);
        lua_pushstring(L, "定位失败");
        return;
    }
    
    fclose(file);
    lua_pushboolean(L, 1);
    return;
}

// 模块函数表
static const luaL_Reg binary_parser_functions[] = {
    {"register_struct", lua_register_struct},
    {"parse_file", lua_parse_file},
    {"parse_at_offset", lua_parse_at_offset},
    {"get_struct_size", lua_get_struct_size},
    {"get_bytes", lua_get_bytes},          // 添加新函数
    {"read_at_offset", lua_read_at_offset}, // 添加新函数
    {NULL, NULL}
};

// Lua 5.1 兼容的模块注册
static void register_functions(lua_State* L, const luaL_Reg* funcs) {
    for (; funcs->name != NULL; funcs++) {
        lua_pushcfunction(L, funcs->func);
        lua_setfield(L, -2, funcs->name);
    }
}

// 模块初始化 - Lua 5.1 兼容版本
BINARY_PARSER_API int luaopen_binary_parser(lua_State* L) 
{
    // 创建BinaryParser实例
    BinaryParser* parser = new BinaryParser();
    
    // 存储在注册表中
    lua_pushlightuserdata(L, parser);
    lua_setfield(L, LUA_REGISTRYINDEX, "BINARY_PARSER");
    
    // 创建模块表 - Lua 5.1 方式
    lua_newtable(L);
    
    // 注册函数
    register_functions(L, binary_parser_functions);
    
    // 添加版本信息
    lua_pushstring(L, "1.0.0");
    lua_setfield(L, -2, "_VERSION");
    
    return 1; // 返回模块表
}
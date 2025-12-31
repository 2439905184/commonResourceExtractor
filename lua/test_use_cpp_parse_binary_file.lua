-- 插件信息
PLUGIN_INFO = {
    name = "MYDAT通用解析器",
    version = "2.0.0",
    author = "小沙盒工作室",
    description = "使用通用二进制解析器的MYDAT插件",
    extensions = {".pck"}
}

-- 加载二进制解析器模块
local binary_parser = require "binary_parser"
local utils = require "utils"
-- 定义MYDAT文件结构
local MYDAT_STRUCTURES = {
    -- 文件头结构
    PackageHeader = {
        name = "PackageHeader",
        fields = {
            {name = "magic", type = "string", size = 4},
            {name = "version", type = "uint32", endian = "little"},
            {name = "total_size", type = "uint64", endian = "little"},
            {name = "file_count", type = "uint32", endian = "little"},
            {name = "index_offset", type = "uint64", endian = "little"},
            {name = "data_offset", type = "uint64", endian = "little"},
            {name = "reserved", type = "bytes", size = 32},
        }
    },
    
    -- 索引条目结构
    IndexEntry = {
        name = "IndexEntry",
        fields = {
            {name = "file_name", type = "string", size = 256},
            {name = "offset", type = "uint64", endian = "little"},
            {name = "size", type = "uint64", endian = "little"},
            {name = "original_size", type = "uint64", endian = "little"},
            {name = "checksum", type = "uint32", endian = "little"},
            {name = "flags", type = "uint8"},
            {name = "reserved", type = "bytes", size = 7},
        }
    },
    
    -- 文件信息（简化的）
    FileInfo = {
        name = "FileInfo",
        fields = {
            {name = "relative_path", type = "cstring"},
            {name = "size", type = "uint64", endian = "little"},
            {name = "checksum", type = "uint32", endian = "little"},
        }
    }
}

-- 注册结构定义
function register_structures()
    print_debug("[Lua] 注册二进制结构定义...")
    
    for name, struct_def in pairs(MYDAT_STRUCTURES) do
        local success, err = pcall(function()
            return binary_parser.register_struct(name, struct_def)
        end)
        if not success then
            print_debug("[Lua] 注册结构失败: " .. name .. " - " .. (err or "未知错误"))
            return false
        end
        print_debug("[Lua] 注册结构成功: " .. name)
    end
    
    return true
end

-- 检查文件是否匹配
function match_file(file_path)
    print_debug("[Lua] 检查文件: " .. file_path)
    
    -- 尝试解析文件头
    local header, err = pcall(function()
        return binary_parser.parse_file(file_path, "PackageHeader")
    end)
    
    if type(header) == "table" then
        -- 检查魔数
        if header.magic == "PACK" then
            print_debug("[Lua] 文件匹配成功: PACK格式")
            return true
        else
            print_debug("[Lua] 魔数不匹配: " .. header.magic)
            return false
        end
    else
        print_debug("[Lua] 解析文件头失败: " .. (err or "未知错误"))
        return false
    end
end

-- 提取单个文件
function extract_file(package_path, output_dir)
    print_debug("[Lua] 提取文件: " .. package_path .. " -> " .. output_dir)
    
    -- 1. 读取文件头
    local header, err = pcall(function()
        return binary_parser.parse_file(package_path, "PackageHeader")
    end)
    if not header then  -- 修改：检查 header 是否为 true（即是否执行成功）
        print_debug("[Lua] 读取文件头失败: ")
        utils.print_table_simple(err)
        print_debug("[Lua] 或未知错误: ")
        return false
    end
    -- 现在 header 是 true，实际数据在 err 中，需要重新赋值
    local actual_header = err
    
    print_debug("[Lua] 文件信息:")
    print_debug("  魔数: " .. actual_header.magic)
    print_debug("  版本: " .. actual_header.version)
    print_debug("  文件数量: " .. actual_header.file_count)
    print_debug("  索引偏移: " .. actual_header.index_offset)
    
    -- 2. 读取索引表
    local index_entries = {}
    local index_size = binary_parser.get_struct_size("IndexEntry")
    
    print_debug("[Lua] 索引条目大小: " .. index_size)
    print_debug("[Lua] 开始读取索引表...")
    
    for i = 1, actual_header.file_count do
        local offset = actual_header.index_offset + (i - 1) * index_size
        local entry, err = pcall(function()
            return binary_parser.parse_at_offset(package_path, "IndexEntry", offset)
        end)
        if not entry then
            print_debug("[Lua] 读取索引条目失败: ")
            return false
        end
        local actual_entry = err
        if type(actual_entry) == "table" then
            -- 清理文件名
            local file_name = actual_entry.file_name
            local null_pos = file_name:find("\0")
            if null_pos then
                file_name = file_name:sub(1, null_pos - 1)
            end
            
            table.insert(index_entries, {
                name = file_name,
                offset = actual_entry.offset,
                size = actual_entry.size,
                checksum = actual_entry.checksum
            })
            
            print_debug("  [" .. i .. "] " .. file_name .. 
                       " (大小: " .. actual_entry.size .. ", 偏移: " .. actual_entry.offset .. ")")
        else
            print_debug("[Lua] 读取索引条目失败: " .. (actual_entry or "未知错误"))
            return false
        end
    end
    
    -- 3. 提取所有文件
    local success_count = 0
    local fail_count = 0
    
    for _, entry in ipairs(index_entries) do
        print_debug("[Lua] 提取文件: " .. entry.name)
        
        -- 构建输出路径
        local output_path = output_dir .. "/" .. entry.name
        
        -- 创建父目录
        local parent_dir = output_path:match("(.*[/\\])")
        if parent_dir then
            os.execute('mkdir "' .. parent_dir .. '" 2>nul || mkdir "' .. parent_dir .. '"')
        end
        
        -- 打开文件并复制数据
        local input_file = io.open(package_path, "rb")
        local output_file = io.open(output_path, "wb")
        
        if input_file and output_file then
            -- 定位到文件数据
            input_file:seek("set", entry.offset)
            
            -- 复制数据
            local buffer_size = 8192
            local remaining = entry.size
            
            while remaining > 0 do
                local to_read = math.min(remaining, buffer_size)
                local data = input_file:read(to_read)
                
                if data then
                    output_file:write(data)
                    remaining = remaining - #data
                else
                    print_debug("[Lua] 读取数据失败")
                    break
                end
            end
            
            input_file:close()
            output_file:close()
            
            if remaining == 0 then
                success_count = success_count + 1
                print_debug("[Lua]   ✓ 提取成功")
            else
                fail_count = fail_count + 1
                print_debug("[Lua]   ✗ 提取失败")
            end
        else
            fail_count = fail_count + 1
            print_debug("[Lua]   ✗ 无法打开文件")
        end
    end
    
    print_debug("[Lua] 提取完成: " .. success_count .. " 成功, " .. fail_count .. " 失败")
    return success_count > 0
end

-- 提取目录
function extract_directory(dir_path, output_dir)
    print_debug("[Lua] 提取目录: " .. dir_path .. " -> " .. output_dir)
    
    -- 遍历目录中的所有.pck文件
    local success = true
    for file in io.popen('dir "' .. dir_path .. '\\*.pck" /b'):lines() do
        local file_path = dir_path .. "/" .. file
        local file_output_dir = output_dir .. "/" .. file:gsub("%.pck$", "")
        
        if match_file(file_path) then
            print_debug("[Lua] 处理文件: " .. file)
            if not extract_file(file_path, file_output_dir) then
                success = false
            end
        else
            print_debug("[Lua] 跳过不匹配的文件: " .. file)
        end
    end
    
    return success
end

-- 初始化插件
function init_plugin()
    print_debug("[Lua] MYDAT插件已初始化")
    if not register_structures() then
        print_debug("[Lua] 注册结构体失败")
        return false
    end
    return true
end

-- 主入口
init_plugin()
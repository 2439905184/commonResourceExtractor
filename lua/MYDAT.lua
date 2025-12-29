require "luaclass"
-- 插件信息表
PLUGIN_INFO = {
    name = "MYDAT",
    version = "1.0.0",
    author = "小沙盒工作室",
    description = "自定义封包格式",
    extensions = {".pck"}
}
PackageHeader = {
    magic = "PACK", -- 4bit
    version = 1, -- 4bit
    total_size = 0, -- 4bit
    file_count = 0, -- 4bit
    index_offset = 0, -- 8bit
    data_offset = 0, --  8bit
    reserved = 0 -- 32bit 保留
}
IndexEntry = {
    file_name, --256bit char
    offset,
    size,
    original_size,
    checksum,
    flags,
    reserved, --7bit 保留
    file_size,
    file_offset
}
FileInfo = {
    relative_path,
    size,
    checksum,
}
--[[
Extractor = {
    listFiles = function()
        local file_list = {}
        for i = 1, index_entries do
            file_list[i] = entry
        end
        return file_list
    end,
    getFileInfo = function(file_name)
        return Fileinfo{entry["file_name"],entry["size"],entry["checksum"]}
    end,
    close = function()
        if package_file then
            package_file:close()
        end
        -- index_entries.clear()
        header = PackageHeader
    end,
    getLastError = function()

    end
}--]]
function Extractor:parseIndexEntry(entry_data)
    local entry = {
        file_name = "",
        offset = 0,
        size = 0,
        original_size = 0,
        checksum = 0,
        flags = 0,
        reserved = "",
        file_name_str = ""
    }
    
    local pos = 1
    
    -- 读取文件名（256字节）
    entry.file_name = string.sub(entry_data, pos, pos + 255)
    pos = pos + 256
    
    -- 读取偏移（8字节，小端序）
    entry.offset = self:readUInt64LE(entry_data, pos)
    pos = pos + 8
    
    -- 读取大小（8字节，小端序）
    entry.size = self:readUInt64LE(entry_data, pos)
    pos = pos + 8
    
    -- 读取原始大小（8字节，小端序）
    entry.original_size = self:readUInt64LE(entry_data, pos)
    pos = pos + 8
    
    -- 读取校验和（4字节，小端序）
    entry.checksum = self:readUInt32LE(entry_data, pos)
    pos = pos + 4
    
    -- 读取标志位（1字节）
    entry.flags = string.unpack("<B", entry_data, pos)
    pos = pos + 1
    
    -- 读取保留区域（7字节）
    entry.reserved = string.sub(entry_data, pos, pos + 6)
    
    -- 清理文件名
    entry.file_name_str = self:cleanFileName(entry.file_name)
    if entry.file_name_str == "" then
        entry.file_name_str = "unknown_" .. #self.index_entries + 1
    end
    
    return entry
end
-- 辅助函数：读取小端序64位整数
function Extractor:readUInt64LE(data, pos)
    local low = string.unpack("<I4", data, pos)
    local high = string.unpack("<I4", data, pos + 4)
    return low + high * 0x100000000
end

-- 辅助函数：读取小端序32位整数
function Extractor:readUInt32LE(data, pos)
    return string.unpack("<I4", data, pos)
end

-- 辅助函数：清理文件名
function Extractor:cleanFileName(file_name)
    -- 去除空字符
    local clean_name = string.match(file_name, "([^%z]+)") or ""
    -- 去除首尾空格
    clean_name = clean_name:match("^%s*(.-)%s*$") or clean_name
    return clean_name
end
-- 重构到path_utils.lua
-- 获取路径的父目录
function getParentPath(path)
    -- 统一路径分隔符为当前系统格式
    local separator = package.config:sub(1, 1)  -- 获取系统路径分隔符
    
    -- 替换所有路径分隔符为当前系统的
    path = path:gsub("[/\\]", separator)
    
    -- 移除末尾的分隔符（如果有）
    path = path:gsub(separator .. "$", "")
    
    -- 查找最后一个分隔符的位置
    local last_sep = path:match(".*" .. separator .. "()")
    
    if last_sep then
        return path:sub(1, last_sep - 2)  -- 返回父目录路径
    end
    
    return ""  -- 如果没有父目录（已经是根目录）
end

-- 更简洁的版本
function parentPath(path)
    local dir = path:match("(.*[/\\])")
    return dir and dir:sub(1, -2) or ""  -- 移除末尾的分隔符
end
function print_table_simple(t)
    if type(t) ~= "table" then
        print("不是table: " .. tostring(t))
        return
    end
    
    for key, value in pairs(t) do
        print(key, value)
    end
end
-- 完整打印table（支持嵌套和格式化）
function dump_table(t, indent, visited)
    -- 参数初始化
    indent = indent or 0
    visited = visited or {}
    
    -- 检查是否已访问过（防止循环引用）
    local id = tostring(t)
    if visited[id] then
        return string.rep("  ", indent) .. "... (已遍历)\n"
    end
    visited[id] = true
    
    -- 检查类型
    local t_type = type(t)
    if t_type ~= "table" then
        return tostring(t)
    end
    
    -- 构建输出字符串
    local result = "{\n"
    local indent_str = string.rep("  ", indent + 1)
    
    -- 遍历table
    for key, value in pairs(t) do
        -- 处理键的显示
        local key_str
        if type(key) == "string" and string.match(key, "^[a-zA-Z_][a-zA-Z0-9_]*$") then
            key_str = key
        else
            key_str = "[" .. tostring(key) .. "]"
        end
        
        -- 处理值的显示
        local value_str
        if type(value) == "table" then
            value_str = dump_table(value, indent + 1, visited)
        else
            value_str = tostring(value)
            if type(value) == "string" then
                value_str = '"' .. value_str .. '"'
            end
        end
        
        result = result .. indent_str .. key_str .. " = " .. value_str .. ",\n"
    end
    
    -- 添加闭合括号
    result = result .. string.rep("  ", indent) .. "}"
    
    return result
end

function bytesToInt32LE(bytes)
    if #bytes < 4 then return 0 end
    local b1, b2, b3, b4 = string.byte(bytes, 1, 4)
    return b1 + b2 * 256 + b3 * 65536 + b4 * 16777216
end

function bytesToInt64LE(bytes)
    if #bytes < 8 then return 0 end
    local low = bytesToInt32LE(string.sub(bytes, 1, 4))
    local high = bytesToInt32LE(string.sub(bytes, 5, 8))
    return low + high * 4294967296
end

-- 或者使用 string.unpack（如果 Lua 5.1 支持）
function readUInt32LE(data, pos)
    if string.unpack then
        return string.unpack("<I4", data, pos)
    else
        -- 手动解析
        local bytes = string.sub(data, pos, pos + 3)
        return bytesToInt32LE(bytes)
    end
end

class "Extractor2"{
    header = PackageHeader,
    last_error = "",
    package_file,
    index_entries = {},
    openPackage = function(self, file_path)
        print("openPackage: " .. file_path)
        self.package_file = io.open(file_path, "rb")
        if not self.package_file then
            self.last_error = "Failed to open package file"
            print("[Lua] ".. last_error)
            return false
        end
        print("[Lua] 封包文件成功打开")
        if not self:readHeader() then
            last_error = "Failed to read package header"
            print("[Lua] ".. last_error)
            return false
        end
        print("[Lua] 文件头读取成功")
        if not self:validateHeader(self.header) then
            last_error = "Invalid package header"
            print("[Lua] ".. last_error)
            return false
        end
        if not self:readIndexTable() then
            last_error = "Failed to read index table"
            print("[Lua] ".. self.last_error)
            return false
        end
        print("[Lua] Package opened: " .. file_path)
        print("Version: ".. self.header["version"])
        print("File count: ".. self.header["file_count"])
        return true
    end;
    readHeader = function(self)
        local header_data = self.package_file:read(64)
        print("[Lua] 读取文件头")
        -- if not header_data or #header_data < 64 then
        --     self.last_error = "Failed to read package header"
        --     print("[Lua] ".. self.last_error)
        --     return false
        -- end
        local pos = 1
        self.header.magic = string.sub(header_data, pos, pos + 3)
        -- 4bit*3个字段
        pos = pos + 4
        self.header.version = bytesToInt32LE(string.sub(header_data,pos,pos+3))
        pos = pos + 4
        self.header.total_size = bytesToInt64LE(string.sub(header_data,pos,pos+7))
        pos = pos + 8
        self.header.index_offset = bytesToInt64LE(string.sub(header_data,pos,pos+7))
        pos = pos + 8
        self.header.data_offset = bytesToInt64LE(string.sub(header_data,pos,pos+7))
        pos = pos + 8
        self.header.reserved = string.sub(header_data,pos,pos+31)
        if self.header.version ~= 1 then
            self.last_error = string.format("Unsupported version: %d", self.header.version)
            return false
        end
        print("[Lua] 文件头读取成功")
        print(string.format("  Magic: %s", self.header.magic))
        print(string.format("  Version: %d", self.header.version))
        print(string.format("  Total size: %d", self.header.total_size))
        print(string.format("  File count: %d", self.header.file_count))
        print(string.format("  Index offset: %d", self.header.index_offset))
        print(string.format("  Data offset: %d", self.header.data_offset))
        return true
    end;
    extractFile = function(self,file_name, output_path)
        local entry = self.index_entries
        local output_file_path = output_file_path + "/" + file_name
        os.execute("mkdir " + getParentPath(output_file_path))
        local output_file = io.open(output_path,"wb")
        if not output_file then
            self.last_error = "Failed to create output file"
            print("[Lua] ".. last_error)
            return false
        end
        if self.package_file:seek("set",entry["offset"]) ~= nil then
            self.last_error = "failed to seek to file data"
            print("[Lua] ".. last_error)
            return false
        end
        local buffer_size = 8192
        local buffer = "";
        local remaining;
        if self.header and self.header.file_count then
            remaining = self.header.file_count
        end
        -- 否则使用索引条目数组的长度
        if self.index_entries and #self.index_entries > 0 then
            remaining = #self.index_entries
        end
        -- 经过ai修复
        while remaining > 0 do 
            local to_read = buffer_size
            if remaining < buffer_size then
                to_read = remaining
            end
            buffer = package_file:read(to_read)
            if not buffer or #buffer < to_read then
                if not buffer then
                    buffer = ""
                end
                self.last_error = "Failed to read file data"
                return false
            end
            local bytes_written = output_file:write(buffer)
            if not bytes_written or bytes_written < #buffer then
                self.last_error = "写入输出文件失败"
                print("[Lua] ".. last_error)
                return false
            end
            if not output_file then
                self.last_error = "Failed to write file data"
                print("[Lua] ".. last_error)
                return false
            end
            remaining = remaining - #buffer
        end
        output_file:close()
    end;
    validateHeader = function(self,header)
        if self.header["magic"] ~= "PACK" then
            last_error  = "Invalid magic"
            return false
        end
        if self.header["version"] ~= 1 then
            last_error  = "Invalid version"
            return false
        end
        return true
    end;
    validateIndexEntry = function(self,entry)
        if entry["offset"] == 0 then
            return false
        end
        if entry["size"] == 0 then
            return true
        end
        if entry["offset"] < self.header["data_offset"] then
            return false
        end
        return true
    end;
    readIndexTable = function(self,)
        print_debug("[Lua] 读取索引表",self.header["index_offset"])
        if not package_file:seek("set",self.header["index_offset"]) then 
            last_error = "Invalid index entry"
            print_debug("[Lua] ".. last_error)
            return false
        end
        print_debug("[Lua] Reading " .. self.header["file_count"])
        self.index_entries = {} 
        -- index_entries.reserve(header["file_count"]) 不需要预分配内存空间
        for i = 1, self.header["file_count"] do
            print_debug("[Lua] 读取索引条目 " .. i .. "/" .. self.header.file_count)
            local entry_data = self.package_file:read(300) -- 256+8+8+8+4+1+7=300字节
            if not entry_data or #entry_data < 300 then
                self.last_error = "索引条目 " .. i .. " 读取失败"
                return false
            end
            local entry = self:parseIndexEntry(entry_data)
            if not entry then
                self.last_error = "索引条目 " .. i .. " 解析失败"
                print_debug("[Lua] ".. self.last_error)
                return false
            end
            if not self:validateIndexEntry(entry) then
                last_error = "Invalid index entry"
                print_debug("[Lua] ".. self.last_error)
                return false
            end
            self.index_entries[i] = entry
        end
        print_debug("[Lua] 索引表读取成功，共 " .. #self.index_entries .. " 个条目")
        return true
    end;
    parseIndexEntry = function(self,entry_data)
        local entry = {
            file_name = "",
            offset = 0,
            size = 0,
            original_size = 0,
            checksum = 0,
            flags = 0,
            reserved = "",
            file_name_str = ""
        }
    
        local pos = 1
        
        -- 读取文件名（256字节）
        entry.file_name = string.sub(entry_data, pos, pos + 255)
        pos = pos + 256
        
        -- 读取偏移（8字节，小端序）
        entry.offset = self:readUInt64LE(entry_data, pos)
        pos = pos + 8
        
        -- 读取大小（8字节，小端序）
        entry.size = self:readUInt64LE(entry_data, pos)
        pos = pos + 8
        
        -- 读取原始大小（8字节，小端序）
        entry.original_size = self:readUInt64LE(entry_data, pos)
        pos = pos + 8
        
        -- 读取校验和（4字节，小端序）
        entry.checksum = self:readUInt32LE(entry_data, pos)
        pos = pos + 4
        
        -- 读取标志位（1字节）
        entry.flags = string.unpack("<B", entry_data, pos)
        pos = pos + 1
        
        -- 读取保留区域（7字节）
        entry.reserved = string.sub(entry_data, pos, pos + 6)
        
        -- 清理文件名
        entry.file_name_str = self:cleanFileName(entry.file_name)
        if entry.file_name_str == "" then
            entry.file_name_str = "unknown_" .. #self.index_entries + 1
        end
        
        return entry
    end;
    extractAll = function(output_dir)
        print_debug("[Lua] 开始解包: " .. output_dir)
        if os.execute("mkdir " .. output_dir) ~= 0 then
            last_error = "failed to create output directory: " .. output_dir
            print_debug("[Lua] ".. last_error)
            return false
        end
        print_debug("[Lua] 输出目录创建成功")
        for i = 1, index_entries do
            local entry = index_entries[i]
            local relative_path = entry["file_name"]
            local full_path = output_dir .. "/" .. relative_path
            print_debug("[Lua] 开始解包: " .. entry["file_name"] .. " to " .. full_path)
            if os.execute("mkdir " .. getParentPath(full_path)) ~= 0 then
                print_debug("[Lua] 每个解包文件的父目录创建成功")
            else
                last_error = "Failed to create output directory: " .. getParentPath(full_path)
                print_debug("[Lua][ERROR] ".. last_error)
                return false
            end
            -- 定位到文件数据
            print_debug("[Lua] seeking to offset: " .. entry["offset"]) 
            if package_file:seek(entry["offset"], "set") ~= nil then
                last_error = "Failed to seek to file data"
                print_debug("[Lua] ".. last_error)
                return false
            end
            local output_file = io.open(full_path,"wb")
            if not output_file then
                last_error = "Failed to create output file" .. full_path
                print_debug("[Lua] ".. last_error)
                return false
            end
            local buffer_size = 8192
            local buffer; --buffer[buffer_size]
            local remaining = entry["size"]
            local total_written = 0
            -- remain代码需要问问ai
            while remaining > 0 do
                local to_read = buffer_size
                local bytes_read = package_file:read(buffer,to_read)
                if bytes_read ~= to_read then
                    last_error = "Failed to read file data" .. to_read .. " bytes,got " .. bytes_read
                    print_debug("[Lua] ".. last_error)
                    return false
                end
                output_file:write(buffer,bytes_read)
                if not output_file then
                    last_error = "Failed to write file data"
                    print_debug("[Lua] ".. last_error)
                    return false
                end
                remaining = remaining - bytes_read
                total_written = total_written + bytes_read
            end
            print_debug("[DEBUG] Successfully wrote " .. total_written .. " bytes to " .. full_path)
            print_debug("  " .. entry["file_name"] .. " (" .. entry["size"] .. " bytes)")
            end
            print_debug("[Lua] 解包完成")
            return true
    end;
}
local extractor2 = Extractor2()
-- 以下都是被调用的解包插件函数
function match_file(file_path)
    local f = io.open(file_path, "rb")
    if f:read(4) == "PACK" then
        return true
    else 
        return false
    end
end
function open_package(package_path)
    return extractor2:openPackage(package_path)
end
function extract_file(package_path, output_dir)
    return extractor2:extractFile(package_path, output_dir)
end
function extract_directory(dir_path, output_dir)
    return extractor2:extractDirectory(dir_path, output_dir)
end
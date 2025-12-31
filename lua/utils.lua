utils = {}
function utils.print_table_simple(t)
    if type(t) ~= "table" then
        print("不是table: " .. tostring(t))
        return
    end
    
    for key, value in pairs(t) do
        print(key, value)
    end
end
function utils.dump_table(t, indent, visited)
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

-- 返回模块表，这是修复的关键部分
return utils
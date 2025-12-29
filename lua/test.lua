print_debug("当前目录:", debug.getinfo(1, "S").source)
print_debug("package.path:", package.path)
print_debug("package.cpath:", package.cpath)
require "luaclass"
-- 尝试列出所有已加载的包
-- print_debug("已加载的包:")
-- for k, v in pairs(package.loaded) do
--     print_debug("  ", k, "=", type(v))
-- end

PLUGIN_INFO = {
    name = "test_call_from_c_cpp",
    version = "1.0.0",
    author = "小沙盒工作室",
    description = "测试 C++ 调用 Lua 函数",
    extensions = {".txt", ".log"}
}
class "MyClass"{
    greet = function(self)
        print("hello from ".. tostring(luaclass(self)))
    end;
}
function call_from_cpp()
    local my_class = MyClass()
    my_class:greet()
    -- print("=== Lua 函数被 C++ 调用 ===")
    -- print("Lua 版本: " .. _VERSION)
    -- print("插件名称: " .. PLUGIN_INFO.name)
    -- print("作者: " .. PLUGIN_INFO.author)
    return true
end
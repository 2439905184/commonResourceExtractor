set_project("commonResourceExtractor")
set_version("0.8.4")
-- 设置其他配置变量
set_configvar("PROJECT_NAME", "commonResourceExtractor")
set_configvar("PROJECT_DESCRIPTION", "commonResourceExtractor")
set_configvar("PROJECT_COMPANY", "littlesandbox")
set_configvar("PROJECT_COPYRIGHT", "Copyright  2025 littlesandbox")

-- 解析版本号
local version = get_config("version") or "0.8.4"
local major, minor, patch = version:match("(%d+)%.(%d+)%.(%d+)")

add_rules("mode.debug", "mode.release")
-- 定义自动生成版本文件的规则
rule("version.files")
    before_build(function (target)
        -- 读取模板文件
        local h_template = io.readfile("version.h.in")
        local rc_template = io.readfile("version.rc.in")
        
        -- 替换占位符
        local replacements = {
            ["@PROJECT_NAME@"] = get_config("PROJECT_NAME"),
            ["@PROJECT_VERSION@"] = version,
            ["@PROJECT_VERSION_MAJOR@"] = major or "0",
            ["@PROJECT_VERSION_MINOR@"] = minor or "8",
            ["@PROJECT_VERSION_PATCH@"] = patch or "4",
            ["@PROJECT_DESCRIPTION@"] = get_config("PROJECT_DESCRIPTION"),
            ["@PROJECT_COMPANY@"] = get_config("PROJECT_COMPANY"),
            ["@PROJECT_COPYRIGHT@"] = get_config("PROJECT_COPYRIGHT"),
            ["@BUILD_DATE@"] = os.date("%Y-%m-%d"),
            ["@BUILD_TIME@"] = os.date("%H:%M:%S"),
            ["@BUILD_TYPE@"] = get_config("mode") or "release"
        }
        
        for placeholder, value in pairs(replacements) do
            h_template = h_template:gsub(placeholder, value)
            rc_template = rc_template:gsub(placeholder, value)
        end
        
        -- 生成 version.h
        local h_file = path.join(target:autogendir(), "include", "version.h")
        os.mkdir(path.directory(h_file))
        io.writefile(h_file, h_template)
        target:add("includedirs", path.directory(h_file))
        
        -- 生成 version.rc
        -- local rc_file = path.join(target:autogendir(), "version.rc")
        local rc_file = path.join("$(curdir)", "version.rc")
        io.writefile(rc_file, rc_template)
        local rc_obj = path.join(target:objectdir(), "version.obj")
        -- os.execv("windres",{"-i",rc_file,"-o",rc_obj})
        -- 添加到构建
        -- target:add("ldflags", rc_obj)
        
        print("已生成版本文件: " .. h_file)
        print("已生成资源文件: " .. rc_file)
    end)
rule("removeAImportLib")
    set_extensions(".a")
    after_build(function(target)
    local import_libs = os.files(target:targetdir() .. "/*.a")
    for _, file in ipairs(import_libs) do
        os.rm(file)
        print("删除导入库："..file)
    end
    end)
target("commonResourceExtractor")
    --set_toolchains("mingw")
    -- set_toolset("rc","windres","D:/mingw64/bin/windres.exe")
    set_kind("binary")
    set_targetdir("bin")
    -- 添加版本文件规则
    add_rules("version.files")
    add_includedirs("thirdparty/lua-5.1.5/src")
    add_files("main.cpp", "plugin.cpp","rang_print.cpp","Global.cpp","utils.cpp","lua_plugin.cpp")
    add_linkdirs("thirdparty/drmingw")
    add_linkdirs("thirdparty/lua-5.1.5/src")
    add_links("exchndl")
    add_links("lua")
    add_ldflags("-static-libgcc")
    add_ldflags("-static-libstdc++")
    -- Windows 特定设置
    if is_mode("debug") then
        add_cxflags("-g")
        add_cxflags("-O0")
    end
    if is_plat("windows") then
        -- add_links("kernel32","psapi")
        add_syslinks("kernel32","psapi")
    end
target("myDatPackerMain")
    set_kind("binary")
    set_targetdir("bin")
    add_files("mydat_main.cpp","mydat_package_format.cpp")
target("avg32")
    set_kind("shared")
    set_targetdir("bin/plugin") 
    add_includedirs("include")
    add_files("plugin/AVG32/AVG32.cpp","string_utils.cpp")
    -- add_rules("removeAImportLib")
target("yu_ris")
    set_kind("shared")
    set_targetdir("bin/plugin") 
    add_includedirs("include")
    add_includedirs("thirdparty/zlib-1.2.3-lib/include")
    -- add_files("thirdparty/zlib-1.2.3-lib/src/zlib-1.2.3/*.c")
    add_linkdirs("thirdparty/zlib-1.2.3-lib/dll")
    add_links("zlib_mingw64_11.1.0_x64")
    add_files("plugin/YU-RIS/YU-RIS.cpp","plugin_common.cpp","crc.cpp")
    -- add_rules("removeAImportLib")
target("mydat")
    set_kind("shared")
    set_targetdir("bin/plugin") 
    add_includedirs("include")
    add_files("plugin/MYDAT/MYDAT.cpp","plugin_common.cpp","mydat_package_format.cpp","rang_print.cpp")
    -- add_rules("removeAImportLib")
    -- after_build(function(target)
    --     import("core.project.task")
    --     task.run("copy_mydat_lua")
    -- end)
target("binary_parser")
    set_kind("shared")
    set_targetdir("bin")
    add_includedirs("thirdparty/lua-5.1.5/etc")
    add_includedirs("thirdparty/lua-5.1.5/src")
    add_includedirs("include")
    add_includedirs("include/lua_plugin")
    add_linkdirs("thirdparty/lua-5.1.5/src")
    add_links("lua")
    add_files("src/lua_plugin/binary_parser.cpp")
    if is_plat("windows") then
        add_files("src/lua_plugin/binary_parser.def")
        add_defines("BINARY_PARSER_EXPORTS")
    end
    after_build(function (target)
        local origin_file = path.join(target:targetdir(), "libbinary_parser.dll")
        local new_file = path.join(target:targetdir(), "binary_parser.dll")        
        if os.isfile(origin_file) then
            -- 使用xmake内置的mv函数
            os.mv(origin_file, new_file)
            print("已重命名: %s -> %s", origin_file, new_file)
        end
    end)
task("copylua")
    set_menu{
            usage = "xmake copylua",
            description = "复制拷贝lua文件",
        }
    on_run(function ()
        -- 获取项目目录
        local project_dir = os.projectdir()
        -- 获取构建目录
        local build_dir = "bin"  -- 注意：是 buildir() 不是 builddir()
        
        print("项目目录: " .. project_dir)
        print("构建目录: " .. build_dir)
        
        local src_utils = path.join(project_dir, "lua", "utils.lua")
        local src_mydat = path.join(project_dir, "lua", "MYDAT.lua")
        local src_test = path.join(project_dir, "lua", "test.lua")
        local src_test_use_cpp_parse_binary_file = path.join(project_dir, "lua", "test_use_cpp_parse_binary_file.lua")
        
        local target_lua_dir = path.join(build_dir, "lua")
        
        -- 确保目标目录存在
        if not os.isdir(target_lua_dir) then
            os.mkdir(target_lua_dir)
            print("创建目标目录: " .. target_lua_dir)
        end
        
        -- 检查源文件是否存在
        if os.isfile(src_mydat) then
            os.cp(src_utils, target_lua_dir)
            os.cp(src_mydat, target_lua_dir)
            os.cp(src_test, target_lua_dir)
            os.cp(src_test_use_cpp_parse_binary_file, target_lua_dir)
            print("复制 lua")
        else
            print("警告: 源文件不存在 - " .. src_mydat)
        end
        
        if os.isfile(src_test) then
            os.cp(src_test, target_lua_dir)
            print("复制 test.lua: " .. src_test .. " -> " .. target_lua_dir)
        else
            print("警告: 源文件不存在 - " .. src_test)
        end
        print("复制完成!")
    end)
task("publish")
    set_menu{
        usage = "xmake publish",
        description = "zip publish",
    }
    on_run(function ()
        import("utils.archive")
        local platform = os.host()
        local arch = os.arch()
        local zipname = string.format("bin/commonResourceExtractor-%s_%s_%s.zip", version, platform, arch)
        print("正在打包到 " .. zipname)
        archive.archive(zipname, {"bin/*"}, {curdir = "."})
        print("打包完成！")
    end)
-- todo
-- task("publish src.zip")
--     set_menu{
--         usage = "xmake publishsrc",
--         description = "zip publish",
--     }
--     on_run(function ()
--         import("core.base.option")
--         import("utils.archive")
--         local platform = os.host()
--         local arch = os.arch()
--         local zipname = string.format("bin/commonResourceExtractor-%s_%s_%s.zip", version, platform, arch)
--         print("正在打包到 " .. zipname)
--         archive.archive(zipname, {"bin/*"}, {curdir = "."})
--         print("打包完成！")
--     end)
--
-- If you want to known more usage about xmake, please see https://xmake.io
--
-- ## FAQ
--
-- You can enter the project directory firstly before building project.
--
--   $ cd projectdir
--
-- 1. How to build project?
--
--   $ xmake
--
-- 2. How to configure project?
--
--   $ xmake f -p [macosx|linux|iphoneos ..] -a [x86_64|i386|arm64 ..] -m [debug|release]
--
-- 3. Where is the build output directory?
--
--   The default output directory is `./build` and you can configure the output directory.
--
--   $ xmake f -o outputdir
--   $ xmake
--
-- 4. How to run and debug target after building project?
--
--   $ xmake run [targetname]
--   $ xmake run -d [targetname]
--
-- 5. How to install target to the system directory or other output directory?
--
--   $ xmake install
--   $ xmake install -o installdir
--
-- 6. Add some frequently-used compilation flags in xmake.lua
--
-- @code
--    -- add debug and release modes
--    add_rules("mode.debug", "mode.release")
--
--    -- add macro definition
--    add_defines("NDEBUG", "_GNU_SOURCE=1")
--
--    -- set warning all as error
--    set_warnings("all", "error")
--
--    -- set language: c99, c++11
--    set_languages("c99", "c++11")
--
--    -- set optimization: none, faster, fastest, smallest
--    set_optimize("fastest")
--
--    -- add include search directories
--    add_includedirs("/usr/include", "/usr/local/include")
--
--    -- add link libraries and search directories
--    add_links("tbox")
--    add_linkdirs("/usr/local/lib", "/usr/lib")
--
--    -- add system link libraries
--    add_syslinks("z", "pthread")
--
--    -- add compilation and link flags
--    add_cxflags("-stdnolib", "-fno-strict-aliasing")
--    add_ldflags("-L/usr/local/lib", "-lpthread", {force = true})
--
-- @endcode
--


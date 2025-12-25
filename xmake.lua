set_project("commonResourceExtractor")
set_version("0.4.1")
-- 设置其他配置变量
set_configvar("PROJECT_NAME", "commonResourceExtractor")
set_configvar("PROJECT_DESCRIPTION", "commonResourceExtractor")
set_configvar("PROJECT_COMPANY", "littlesandbox")
set_configvar("PROJECT_COPYRIGHT", "Copyright  2025 littlesandbox")

-- 解析版本号
local version = get_config("version") or "0.4.1"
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
            ["@PROJECT_VERSION_MINOR@"] = minor or "4",
            ["@PROJECT_VERSION_PATCH@"] = patch or "1",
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

target("commonResourceExtractor")
    --set_toolchains("mingw")
    -- set_toolset("rc","windres","D:/mingw64/bin/windres.exe")
    set_kind("binary")
    set_targetdir("bin")
    -- 添加版本文件规则
    add_rules("version.files")
    -- 添加源文件
    add_files("main.cpp", "plugin.cpp","rang_print.cpp","Global.cpp")
    -- add_linkdirs("bin/plugin")
    -- add_links("avg32","yu_ris","mydat")
    -- Windows 特定设置
    if is_plat("windows") then
        --[[PSAPI（Process Status API）是Windows提供的一个API，用于获取进程状态信息。在获取进程模块信息（如枚举进程加载的模块）时，我们需要使用PSAPI中的函数，例如EnumProcessModules、GetModuleFileNameEx等。这些函数在psapi.h中声明，并需要链接psapi.lib库。

但是，在获取当前进程的模块信息时，也可以使用Kernel32.dll中的函数，例如GetModuleFileName和GetModuleHandle。这些函数不需要额外链接psapi.lib。

然而，如果我们想要枚举进程的所有模块（包括其他进程），就必须使用PSAPI。对于当前进程，我们也可以使用PSAPI，但通常使用Kernel32的函数更简单。

注意：在Windows XP及更高版本中，PSAPI函数已经被合并到Kernel32中，所以实际上在链接时，我们可能不需要额外的库。但是为了确保兼容性，建议按照文档要求链接psapi.lib。]]
        add_links("kernel32","psapi")
        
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
target("yu_ris")
    set_kind("shared")
    set_targetdir("bin/plugin") 
    add_includedirs("include")
    add_files("plugin/YU-RIS/YU-RIS.cpp","plugin_common.cpp")
target("mydat")
    set_kind("shared")
    set_targetdir("bin/plugin") 
    add_includedirs("include")
    add_files("plugin/MYDAT/MYDAT.cpp","plugin_common.cpp","mydat_package_format.cpp","rang_print.cpp")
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


set_project("commonResourceExtractor")
set_version("0.2.1")  -- 这会自动设置 version 变量

-- 设置其他配置变量
set_configvar("project_name", "commonResourceExtractor")
set_configvar("description", "commonResourceExtractor")
set_configvar("company", "littlesandbox")
set_configvar("copyright", "Copyright  2025 littlesandbox")

-- 解析版本号
local version = get_config("version") or "1.0.0"
local major, minor, patch = version:match("(%d+)%.(%d+)%.(%d+)")
set_configvar("version_major", major or "1")
set_configvar("version_minor", minor or "0")
set_configvar("version_patch", patch or "0")

add_rules("mode.debug", "mode.release")

target("commonResourceExtractor")
    set_kind("binary")
     on_config(function (target)
        -- 生成 version.h
        local version_dir = path.join(target:autogendir(), "include")
        local version_file = path.join(version_dir, "version.h")
        
        local version_content = string.format([[
#pragma once

// 项目信息
#define PROJECT_NAME        "commonResourceExtractor"
#define PROJECT_VERSION     "%s"
#define PROJECT_VERSION_MAJOR %d
#define PROJECT_VERSION_MINOR %d
#define PROJECT_VERSION_PATCH %d
#define PROJECT_DESCRIPTION "通用游戏资源提取工具"
#define PROJECT_COMPANY     "小沙盒工作室"
#define PROJECT_COPYRIGHT   "Copyright © 2025 小沙盒工作室"

// 构建信息
#define BUILD_DATE          "%s"
#define BUILD_TIME          "%s"
#define BUILD_TYPE          "%s"

// 使用说明：
// 在代码中包含此头文件： #include "version.h"
// 然后可以使用 PROJECT_VERSION, BUILD_DATE 等宏
]],
            version,
            tonumber(major) or 0,
            tonumber(minor) or 2,
            tonumber(patch) or 1,
            os.date("%Y-%m-%d"),
            os.date("%H:%M:%S"),
            get_config("mode") or "release"
        )
        
        -- 确保目录存在并写入文件
        os.mkdir(version_dir)
        io.writefile(version_file, version_content)
        
        -- 添加到包含目录
        target:add("includedirs", version_dir)
        
        -- 生成 version.rc（Windows 资源文件）
        if is_plat("windows") then
            local rc_file = path.join(target:autogendir(), "version.rc")
            local rc_content = string.format([[
#include <windows.h>

VS_VERSION_INFO VERSIONINFO
FILEVERSION     %d,%d,%d,0
PRODUCTVERSION  %d,%d,%d,0
FILEFLAGSMASK   VS_FFI_FILEFLAGSMASK
#ifdef _DEBUG
FILEFLAGS       VS_FF_DEBUG
#else
FILEFLAGS       0x0L
#endif
FILEOS          VOS_NT_WINDOWS32
FILETYPE        VFT_APP
FILESUBTYPE     VFT2_UNKNOWN

BEGIN
    BLOCK "StringFileInfo"
    BEGIN
        BLOCK "080404b0"
        BEGIN
            VALUE "CompanyName",        "小沙盒工作室\0"
            VALUE "FileDescription",    "通用游戏资源提取工具\0"
            VALUE "FileVersion",        "%s\0"
            VALUE "LegalCopyright",     "Copyright © 2025 小沙盒工作室\0"
            VALUE "OriginalFilename",   "commonResourceExtractor.exe\0"
            VALUE "ProductName",        "Common Resource Extractor\0"
            VALUE "ProductVersion",     "%s\0"
        END
    END
    
    BLOCK "VarFileInfo"
    BEGIN
        VALUE "Translation", 0x804, 1200
    END
END
]],
                tonumber(major) or 0,
                tonumber(minor) or 2,
                tonumber(patch) or 0,
                tonumber(major) or 1,
                tonumber(minor) or 0,
                tonumber(patch) or 0,
                version,
                version
            )
            
            io.writefile(rc_file, rc_content)
            target:add("files", rc_file)
        end
    end)
    -- 添加源文件
    add_files("main.cpp", "plugin.cpp")
    set_targetdir("bin") 
    --add_files("version.rc")
target("avg32")
    set_kind("shared")
    set_targetdir("bin/plugin") 
    add_includedirs("include")
    add_files("plugin/AVG32/AVG32.cpp")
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


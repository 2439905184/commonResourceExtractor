#include <stdio.h>
#include <Windows.h>
#include <iostream>
// 参考https://learn.microsoft.com/zh-cn/windows/win32/debug/system-error-codes--0-499-
// 2 系统找不到指定的文件 ,4 (0x4)系统无法打开该文件。
void show_last_error()
{
    DWORD error = GetLastError();
    // 获取错误描述
    LPVOID errorMsg;
    FormatMessage(
        FORMAT_MESSAGE_ALLOCATE_BUFFER |
            FORMAT_MESSAGE_FROM_SYSTEM |
            FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL,
        error,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPTSTR)&errorMsg,
        0, NULL);

    printf("加载 DLL 失败！\n");
    printf("错误代码: %d\n", error);
    printf("错误描述: %s\n", (char *)errorMsg);
    std::cerr << "DLL加载失败: " << error << std::endl;
}
#include <stdio.h>
#include <Windows.h>
#include <iostream>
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
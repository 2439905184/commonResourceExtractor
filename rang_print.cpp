// 这个自定义封装存在一些问题 不要使用
#include "include/rang_print.h"
#include <cstdarg>
#include <cstdio>
#include <memory>
void rang_print(rang::fg printType,std::string &message)
{
    std::cout << printType << message << CMD_RESET<< std::endl;
}
void rang_print(rang::fg printType,const char* message2 ...)
{
    std::string result = message2;

    va_list args;
    va_start(args, message2);

    const char *next_message = va_arg(args, const char *); // 获取下一个参数
    while (next_message != nullptr)                        // 当参数不为nullptr时继续拼接
    {
        result += next_message;
        next_message = va_arg(args, const char *);
    }

    va_end(args);

    std::cout << printType << result << CMD_RESET << std::endl;
}
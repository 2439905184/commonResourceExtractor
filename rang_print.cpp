#include "include/rang_print.h"
void rang_print(rang::fg printType,std::string& message)
{
    std::cout << printType << message << CMD_RESET<< std::endl;
}
void rang_print(rang::fg printType,const char* message)
{
    std::cout << printType << message << CMD_RESET<< std::endl;
}
#ifndef RANG_PRINT_H
#define RANG_PRINT_H
#include "cmd.h"
#include <iostream>
void rang_print(rang::fg,std::string& message);
void rang_print(rang::fg,const char* message);
#endif
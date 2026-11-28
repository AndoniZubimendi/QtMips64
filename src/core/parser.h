// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

#include <string_view>

namespace qtmips64 {

int delimiter(int c);
int compare(std::string_view first, std::string_view second);
const char* skip(const char* ptr, char c);
const char* skipover(const char* ptr, char c);
int is_symbol(const char* start);
const char* eatwhite(const char* ptr);
int getreg(const char*& ptr);
int fgetreg(const char*& ptr);

// Aligns ptr up to the next num-byte boundary.
int alignment(int ptr, int num);

WORD64 strtoint64(const char* ptr, const char** end, int base);
bool getdouble(const char*& ptr, double* value);
bool getfullnum(const char*& ptr, WORD64* value);
bool getnum(const char*& ptr, WORD32* value);
bool getsym(const symbol_table* table, int size, const char*& ptr, WORD32* value);

} // namespace qtmips64

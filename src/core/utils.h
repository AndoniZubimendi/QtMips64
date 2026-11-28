// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

#include <string_view>

namespace qtmips64 {

extern int bits(int);
extern int sprintnbits(char*, WORD32, int);
extern WORD32 pack32(const BYTE*);
extern void unpack32(WORD32, BYTE*);
extern SIGNED16 pack16(const BYTE*);
extern void unpack16(SIGNED16, BYTE*);
extern WORD64 pack(const BYTE*);
extern void unpack(WORD64, BYTE*);
extern void sprintword32(char*, WORD32);
extern void sprintdouble(char*, double);
extern void sprintword(char*, WORD64);
extern BOOL in_range(WORD32, WORD32);
extern int delimiter(int);
extern int compare(std::string_view, std::string_view);
extern const char* skip(const char*, char);
extern const char* skipover(const char*, char);
extern int is_symbol(const char*);
extern const char* eatwhite(const char*);
extern int fgetreg(const char*&);
extern int alignment(int, int);
extern int getreg(const char*&);
extern WORD64 strtoint64(const char*, const char**, int);
extern BOOL getdouble(const char*& ptr, double*);
extern BOOL getfullnum(const char*&, WORD64*);
extern BOOL getnum(const char*&, WORD32*);
extern BOOL getsym(symbol_table*, int, const char*&, WORD32*);
extern void init_processor(processor*, int, int);
extern void init_pipeline(pipeline*, int, int, int);
extern int clock_tick(pipeline*, processor*, BOOL, BOOL, BOOL, RESULT*);
extern char* registerName(int regnum, char* buffer, BOOL registerAsNumber);

} // namespace qtmips64

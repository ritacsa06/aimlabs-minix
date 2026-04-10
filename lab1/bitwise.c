Homepage
Primary navigation
Project
G
GRUPO_2LEIC06_4

Pinned

Manage

Plan

Code

Build

Secure

Deploy

Operate

Monitor

Analyze

Settings
LCom 26
PL
GRUPO_2LEIC06_4
Files
la
‎b1‎
.mini
‎x-src‎
.vs
‎code‎
ser
‎vice‎
bitw
‎ise.c‎
bitw
‎ise.h‎
compile
‎_run.sh‎
mai
‎n.c‎
rt
‎c.c‎
rt
‎c.h‎
READ
‎ME.md‎
grupo_2leic06_4
lab1
bitwise.c
bitwise.c

1 Open
user avatar
finalização do lab1
Most recent commit.
Nuno Sousa authored 1 month ago
eb63d974
bitwise.c
662 B
#include "bitwise.h"
#include <stdarg.h>
uint8_t clear(uint8_t msk, int pos) {
    return msk & ~(1 << pos);
}
uint8_t set(uint8_t msk, int pos) {
    return msk | (1 << pos);
}
bool is_set(uint8_t msk, int pos) {
    return (msk >> pos) & 1;
}
uint8_t lsb(uint16_t wide_msk) {
    return wide_msk & 0xFF;
}
uint8_t msb(uint16_t wide_msk) {
    return (wide_msk >> 8) & 0xFF;
}
uint8_t mask(int pos, ...) {
    uint8_t result = 0;
    va_list args;
    va_start(args, pos);
    
    int current = pos;
    while (current != MSK_END) {
        result |= (1 << current);
        current = va_arg(args, int);
    }
    
    va_end(args);
    return result;
}

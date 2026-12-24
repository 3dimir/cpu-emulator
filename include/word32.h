//
// Created by Michael Phipps on 8/14/26.
//

#ifndef FALL2026_WORD32_H
#define FALL2026_WORD32_H
#include "bit.h"
#include "word16.h"
typedef bit* word32;

word32 create32();
void setNbit32(int, bit, word32);
bit getNbit32(int, word32);
bit equals32(word32, word32);

void and32 (word32 x, word32 y, word32 result);
void or32 (word32 x, word32 y, word32 result);
void xor32 (word32 x, word32 y, word32 result);
void not32(word32 x, word32 result);
char *toString32(word32 x);
void getBottomHalf(word32 x, word16 y);
void getTopHalf(word32 x, word16 y);
#endif //FALL2026_WORD32_H

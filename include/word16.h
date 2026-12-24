//
// Created by Michael Phipps on 8/14/26.
//

#ifndef FALL2026_WORD16_H
#define FALL2026_WORD16_H
#include "bit.h"
typedef bit* word16;

word16 create16();
void setNbit16(int, bit, word16);
bit getNbit16(int, word16);
bit equals16(word16, word16);

void and16 (word16 x, word16 y, word16 result);
void or16 (word16 x, word16 y, word16 result);
void xor16 (word16 x, word16 y, word16 result);
void not16(word16 x, word16 result);
char *toString16(word16 x);
#endif //FALL2026_WORD16_H

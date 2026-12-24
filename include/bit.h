#ifndef FALL2026_BIT_H
#define FALL2026_BIT_H
#include "stdbool.h"
typedef bool bit;
bit and (bit x, bit y);
bit or (bit x, bit y);
bit xor (bit x, bit y);
bit not(bit x);
bit equals(bit x, bit y);
char *toString(bit x);
#endif //FALL2026_BIT_H

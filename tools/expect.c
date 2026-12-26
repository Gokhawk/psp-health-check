#include <stdio.h>
#include "../src/calc.h"
int main(void) { printf("#define EXPECT_INT 0x%08xu\n#define EXPECT_FLOAT 0x%08xu\n", calc_int(), calc_float()); }

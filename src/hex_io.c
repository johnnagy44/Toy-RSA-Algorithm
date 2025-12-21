#include "hex_io.h"

/**
 * Read a 32-bit unsigned integer from file in hexadecimal format.
 */
uint32_t read_hex_u32(FILE *f)
{
    uint32_t value = 0;
    fscanf(f, "%x", &value);
    return value;
}

/**
 * Write a 32-bit unsigned integer to file in hexadecimal format.
 */
void write_hex_u32(FILE *f, uint32_t x)
{
    fprintf(f, "%08X\n", x);
}

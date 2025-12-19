#ifndef HEX_IO_H
#define HEX_IO_H

#include <stdint.h>
#include <stdio.h>

uint32_t read_hex_u32(FILE *f);
void write_hex_u32(FILE *f, uint32_t x);

#endif

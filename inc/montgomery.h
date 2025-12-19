#ifndef MONTGOMERY_H
#define MONTGOMERY_H

#include <stdint.h>

typedef struct {
    uint32_t N;
    uint32_t invN;
    uint32_t R2modN;
} mont_ctx_t;

void mont_init(mont_ctx_t *ctx, uint32_t N);

uint32_t mont_red(uint64_t x, mont_ctx_t *ctx);
uint32_t mont_mul(uint32_t a, uint32_t b, mont_ctx_t *ctx);
uint32_t mont_from_normal(uint32_t a, mont_ctx_t *ctx);
uint32_t mont_to_normal(uint32_t a, mont_ctx_t *ctx);

#endif

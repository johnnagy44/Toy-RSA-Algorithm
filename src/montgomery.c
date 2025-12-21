#include "montgomery.h"
#include "number_theory.h"

/**
 * Initialize Montgomery context for modulus N.
 * R = 2^32 (implicit, since we use 32-bit arithmetic)
 * invN = -N^(-1) mod R
 * R2modN = R^2 mod N
 */
void mont_init(mont_ctx_t *ctx, uint32_t N)
{
    ctx->N = N;

    // Compute -N^(-1) mod 2^32 using extended Euclidean algorithm
    // We need invN such that N * invN ≡ -1 (mod 2^32)
    // i.e., invN = -N^(-1) mod 2^32

    // Using Newton's method for modular inverse mod 2^k
    // Start with x = 1, then x = x * (2 - N * x) mod 2^k
    uint32_t x = 1;
    for (int i = 0; i < 5; i++)
    { // 5 iterations is enough for 32 bits
        x = x * (2 - N * x);
    }
    ctx->invN = (uint32_t)(-(int32_t)x); // -N^(-1) mod 2^32

    // Compute R^2 mod N where R = 2^32
    // R mod N = 2^32 mod N
    uint64_t R = ((uint64_t)1 << 32) % N;
    // R^2 mod N
    ctx->R2modN = (uint32_t)((R * R) % N);
}

/**
 * Montgomery reduction: compute x * R^(-1) mod N
 * where R = 2^32
 */
uint32_t mont_red(uint64_t x, mont_ctx_t *ctx)
{
    // m = (x mod R) * invN mod R
    uint32_t m = (uint32_t)x * ctx->invN;

    // t = (x + m * N) / R
    uint64_t t = (x + (uint64_t)m * ctx->N) >> 32;

    // If t >= N, subtract N
    if (t >= ctx->N)
    {
        t -= ctx->N;
    }

    return (uint32_t)t;
}

/**
 * Montgomery multiplication: compute a * b * R^(-1) mod N
 * Both a and b should be in Montgomery form.
 */
uint32_t mont_mul(uint32_t a, uint32_t b, mont_ctx_t *ctx)
{
    uint64_t product = (uint64_t)a * b;
    return mont_red(product, ctx);
}

/**
 * Convert from normal form to Montgomery form: a -> a * R mod N
 */
uint32_t mont_from_normal(uint32_t a, mont_ctx_t *ctx)
{
    // a * R mod N = mont_red(a * R^2 mod N)
    return mont_mul(a, ctx->R2modN, ctx);
}

/**
 * Convert from Montgomery form to normal form: a -> a * R^(-1) mod N
 */
uint32_t mont_to_normal(uint32_t a, mont_ctx_t *ctx)
{
    return mont_red((uint64_t)a, ctx);
}

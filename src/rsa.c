#include "rsa.h"
#include "montgomery.h"
#include "number_theory.h"
#include <stdlib.h>
#include <time.h>

/**
 * Simple primality test using trial division.
 * For a toy implementation, this is sufficient.
 */
static int is_prime(uint32_t n)
{
    if (n < 2)
        return 0;
    if (n == 2)
        return 1;
    if (n % 2 == 0)
        return 0;

    for (uint32_t i = 3; i * i <= n; i += 2)
    {
        if (n % i == 0)
            return 0;
    }
    return 1;
}

/**
 * Generate a random prime number in the range [min, max].
 */
static uint32_t random_prime(uint32_t min, uint32_t max)
{
    uint32_t candidate;
    do
    {
        candidate = min + (rand() % (max - min + 1));
        // Make sure it's odd
        if (candidate % 2 == 0)
            candidate++;
    } while (!is_prime(candidate));
    return candidate;
}

/**
 * Modular exponentiation using Montgomery multiplication.
 * Computes base^exp mod mod.
 */
static uint32_t mod_exp_mont(uint32_t base, uint32_t exp, uint32_t mod)
{
    if (mod == 1)
        return 0;

    mont_ctx_t ctx;
    mont_init(&ctx, mod);

    // Convert base to Montgomery form
    uint32_t mont_base = mont_from_normal(base % mod, &ctx);
    uint32_t mont_result = mont_from_normal(1, &ctx);

    // Square-and-multiply algorithm
    while (exp > 0)
    {
        if (exp & 1)
        {
            mont_result = mont_mul(mont_result, mont_base, &ctx);
        }
        mont_base = mont_mul(mont_base, mont_base, &ctx);
        exp >>= 1;
    }

    // Convert result back to normal form
    return mont_to_normal(mont_result, &ctx);
}

/**
 * Generate RSA key pair.
 * e: public exponent
 * d: private exponent
 * n: modulus (n = p * q)
 */
void rsa_generate(uint32_t *e, uint32_t *d, uint32_t *n)
{
    static int seeded = 0;
    if (!seeded)
    {
        srand((unsigned int)time(NULL));
        seeded = 1;
    }

    // Generate two distinct primes p and q
    // For a toy implementation, use small primes (16-bit range for 32-bit n)
    uint32_t p = random_prime(256, 65535);
    uint32_t q;
    do
    {
        q = random_prime(256, 65535);
    } while (q == p);

    // Compute n = p * q
    *n = p * q;

    // Compute Euler's totient: phi(n) = (p-1) * (q-1)
    uint32_t phi = (p - 1) * (q - 1);

    // Choose e such that 1 < e < phi and gcd(e, phi) = 1
    // Common choice is e = 65537, but we need to ensure it's coprime with phi
    *e = 65537;
    while (gcd(*e, phi) != 1)
    {
        (*e) += 2; // Try next odd number
    }

    // Compute d = e^(-1) mod phi
    *d = modinv(*e, phi);
}

/**
 * RSA encryption: c = p^e mod n
 */
uint32_t rsa_encrypt(uint32_t p, uint32_t e, uint32_t n)
{
    return mod_exp_mont(p, e, n);
}

/**
 * RSA decryption: p = c^d mod n
 */
uint32_t rsa_decrypt(uint32_t c, uint32_t d, uint32_t n)
{
    return mod_exp_mont(c, d, n);
}

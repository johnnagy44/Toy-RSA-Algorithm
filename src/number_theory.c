#include "number_theory.h"

/**
 * Compute the greatest common divisor of a and b using Euclidean algorithm.
 */
uint32_t gcd(uint32_t a, uint32_t b)
{
    while (b != 0)
    {
        uint32_t t = b;
        b = a % b;
        a = t;
    }
    return a;
}

/**
 * Compute the modular inverse of a modulo m using Extended Euclidean Algorithm.
 * Returns x such that (a * x) mod m = 1.
 * Assumes gcd(a, m) = 1.
 */
uint32_t modinv(uint32_t a, uint32_t m)
{
    int64_t m0 = m;
    int64_t x0 = 0, x1 = 1;
    int64_t aa = a;

    if (m == 1)
    {
        return 0;
    }

    while (aa > 1)
    {
        int64_t q = aa / m0;
        int64_t t = m0;

        m0 = aa % m0;
        aa = t;
        t = x0;

        x0 = x1 - q * x0;
        x1 = t;
    }

    if (x1 < 0)
    {
        x1 += m;
    }

    return (uint32_t)x1;
}

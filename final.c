#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

/*============================================================================
 * Montgomery Multiplication Context
 *============================================================================*/
typedef struct
{
    uint32_t N;      /* Modulus */
    uint32_t invN;   /* N^(-1) mod R, where R = 2^32 */
    uint32_t R2modN; /* R^2 mod N, where R = 2^32 */
} mont_ctx_t;

/*============================================================================
 * Number Theory Functions
 *============================================================================*/

/* Greatest Common Divisor using Euclidean algorithm */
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

/* Modular inverse using Extended Euclidean Algorithm */
/* Returns x such that (a * x) mod m = 1 */
uint32_t modinv(uint32_t a, uint32_t m)
{
    int64_t m0 = m;
    int64_t x0 = 0, x1 = 1;
    int64_t aa = a;

    if (m == 1)
        return 0;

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
        x1 += m;
    return (uint32_t)x1;
}

/*============================================================================
 * Montgomery Multiplication Functions
 *============================================================================*/

/* Initialize Montgomery context for modulus N */
/* R = 2^32, invN = N^(-1) mod R, R2modN = R^2 mod N */
void mont_init(mont_ctx_t *ctx, uint32_t N)
{
    ctx->N = N;

    /* Compute N^(-1) mod 2^32 using Newton's method */
    /* Newton iteration: x = x * (2 - N * x) mod 2^32 */
    uint32_t x = 1;
    for (int i = 0; i < 5; i++)
    {
        x = x * (2 - N * x);
    }
    ctx->invN = x; /* invN = N^(-1) mod R */

    /* Compute R^2 mod N where R = 2^32 */
    uint64_t R = ((uint64_t)1 << 32) % N;
    ctx->R2modN = (uint32_t)((R * R) % N);
}

/* Montgomery reduction: REDC(x) = x * invR mod N */
/* Pseudocode from specification:
 * uint64_t t1 = x;
 * uint64_t t2 = (uint64_t)((uint32_t)x*invN)*N;
 * x = (uint32_t)((t1-t2)>>32);
 * x += N & -(t1<t2);
 */
uint32_t mont_red(uint64_t x, mont_ctx_t *ctx)
{
    uint64_t t1 = x;
    uint64_t t2 = (uint64_t)((uint32_t)x * ctx->invN) * ctx->N;
    uint32_t result = (uint32_t)((t1 - t2) >> 32);
    result += ctx->N & -(t1 < t2); /* Conditional add N if t1 < t2 */
    return result;
}

/* Montgomery multiplication: a * b * R^(-1) mod N */
uint32_t mont_mul(uint32_t a, uint32_t b, mont_ctx_t *ctx)
{
    return mont_red((uint64_t)a * b, ctx);
}

/* Convert to Montgomery form: a -> a * R mod N */
uint32_t mont_from_normal(uint32_t a, mont_ctx_t *ctx)
{
    return mont_mul(a, ctx->R2modN, ctx);
}

/* Convert from Montgomery form: a -> a * R^(-1) mod N */
uint32_t mont_to_normal(uint32_t a, mont_ctx_t *ctx)
{
    return mont_red((uint64_t)a, ctx);
}

/*============================================================================
 * Modular Exponentiation using Montgomery Multiplication
 *============================================================================*/

/* Compute base^exp mod mod using Montgomery multiplication */
uint32_t mod_exp_mont(uint32_t base, uint32_t exp, uint32_t mod)
{
    if (mod <= 1)
        return 0;

    mont_ctx_t ctx;
    mont_init(&ctx, mod);

    uint32_t mont_base = mont_from_normal(base % mod, &ctx);
    uint32_t mont_result = mont_from_normal(1, &ctx);

    /* Square-and-multiply algorithm */
    while (exp > 0)
    {
        if (exp & 1)
        {
            mont_result = mont_mul(mont_result, mont_base, &ctx);
        }
        mont_base = mont_mul(mont_base, mont_base, &ctx);
        exp >>= 1;
    }

    return mont_to_normal(mont_result, &ctx);
}

/*============================================================================
 * RSA Functions
 *============================================================================*/

/* Simple primality test using trial division */
int is_prime(uint32_t n)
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

/* Generate a random prime in range [min, max] */
uint32_t random_prime(uint32_t min, uint32_t max)
{
    uint32_t candidate;
    do
    {
        candidate = min + (rand() % (max - min + 1));
        if (candidate % 2 == 0)
            candidate++;
    } while (!is_prime(candidate));
    return candidate;
}

/* Generate RSA key pair */
void rsa_generate(uint32_t *e, uint32_t *d, uint32_t *n)
{
    srand((unsigned int)time(NULL));

    /* Generate two distinct primes p and q (16-bit range for 32-bit n) */
    uint32_t p = random_prime(256, 65535);
    uint32_t q;
    do
    {
        q = random_prime(256, 65535);
    } while (q == p);

    /* n = p * q */
    *n = p * q;

    /* phi(n) = (p-1) * (q-1) */
    uint32_t phi = (p - 1) * (q - 1);

    /* Choose e such that gcd(e, phi) = 1 */
    *e = 65537;
    while (gcd(*e, phi) != 1)
    {
        (*e) += 2;
    }

    /* d = e^(-1) mod phi */
    *d = modinv(*e, phi);
}

/* RSA encryption: C = P^e mod n */
uint32_t rsa_encrypt(uint32_t P, uint32_t e, uint32_t n)
{
    return mod_exp_mont(P, e, n);
}

/* RSA decryption: P = C^d mod n */
uint32_t rsa_decrypt(uint32_t C, uint32_t d, uint32_t n)
{
    return mod_exp_mont(C, d, n);
}

/*============================================================================
 * File I/O Functions
 *============================================================================*/

/* Read a hex value from file */
uint32_t read_hex_from_file(FILE *f)
{
    uint32_t val = 0;
    fscanf(f, "%x", &val);
    return val;
}

/* Write a hex value to file (8 digits, uppercase) */
void write_hex_to_file(FILE *f, uint32_t val)
{
    fprintf(f, "%08X", val);
}

/*============================================================================
 * Main Program
 *============================================================================*/

void print_usage(const char *prog)
{
    printf("Usage:\n");
    printf("  %s g public_key.txt private_key.txt\n", prog);
    printf("  %s e public_key.txt plaintext.txt ciphertext.txt\n", prog);
    printf("  %s d private_key.txt ciphertext.txt plaintext.txt\n", prog);
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        print_usage(argv[0]);
        return 1;
    }

    char mode = argv[1][0];

    if (mode == 'g')
    {
        /* Generate keys */
        if (argc != 4)
        {
            printf("Error: generate requires 2 file arguments\n");
            print_usage(argv[0]);
            return 1;
        }

        uint32_t e, d, n;
        rsa_generate(&e, &d, &n);

        /* Write public key (e, n) */
        FILE *pub = fopen(argv[2], "w");
        if (!pub)
        {
            printf("Error: cannot open %s for writing\n", argv[2]);
            return 1;
        }
        write_hex_to_file(pub, e);
        fprintf(pub, " ");
        write_hex_to_file(pub, n);
        fprintf(pub, "\n");
        fclose(pub);

        /* Write private key (d, n) */
        FILE *priv = fopen(argv[3], "w");
        if (!priv)
        {
            printf("Error: cannot open %s for writing\n", argv[3]);
            return 1;
        }
        write_hex_to_file(priv, d);
        fprintf(priv, " ");
        write_hex_to_file(priv, n);
        fprintf(priv, "\n");
        fclose(priv);

        printf("Key generation complete.\n");
        printf("Public key written to: %s\n", argv[2]);
        printf("Private key written to: %s\n", argv[3]);
    }
    else if (mode == 'e')
    {
        /* Encrypt */
        if (argc != 5)
        {
            printf("Error: encrypt requires 3 file arguments\n");
            print_usage(argv[0]);
            return 1;
        }

        /* Read public key */
        FILE *pub = fopen(argv[2], "r");
        if (!pub)
        {
            printf("Error: cannot open %s for reading\n", argv[2]);
            return 1;
        }
        uint32_t e = read_hex_from_file(pub);
        uint32_t n = read_hex_from_file(pub);
        fclose(pub);

        if (n == 0)
        {
            printf("Error: invalid modulus n=0 in public key\n");
            return 1;
        }

        /* Read plaintext */
        FILE *plain = fopen(argv[3], "r");
        if (!plain)
        {
            printf("Error: cannot open %s for reading\n", argv[3]);
            return 1;
        }
        uint32_t P = read_hex_from_file(plain);
        fclose(plain);

        /* Encrypt: C = P^e mod n */
        uint32_t C = rsa_encrypt(P, e, n);

        /* Write ciphertext */
        FILE *cipher = fopen(argv[4], "w");
        if (!cipher)
        {
            printf("Error: cannot open %s for writing\n", argv[4]);
            return 1;
        }
        write_hex_to_file(cipher, C);
        fprintf(cipher, "\n");
        fclose(cipher);

        printf("Encryption complete.\n");
    }
    else if (mode == 'd')
    {
        /* Decrypt */
        if (argc != 5)
        {
            printf("Error: decrypt requires 3 file arguments\n");
            print_usage(argv[0]);
            return 1;
        }

        /* Read private key */
        FILE *priv = fopen(argv[2], "r");
        if (!priv)
        {
            printf("Error: cannot open %s for reading\n", argv[2]);
            return 1;
        }
        uint32_t d = read_hex_from_file(priv);
        uint32_t n = read_hex_from_file(priv);
        fclose(priv);

        /* Read ciphertext */
        FILE *cipher = fopen(argv[3], "r");
        if (!cipher)
        {
            printf("Error: cannot open %s for reading\n", argv[3]);
            return 1;
        }
        uint32_t C = read_hex_from_file(cipher);
        fclose(cipher);

        /* Decrypt: P = C^d mod n */
        uint32_t P = rsa_decrypt(C, d, n);

        /* Write plaintext */
        FILE *plain = fopen(argv[4], "w");
        if (!plain)
        {
            printf("Error: cannot open %s for writing\n", argv[4]);
            return 1;
        }
        write_hex_to_file(plain, P);
        fprintf(plain, "\n");
        fclose(plain);

        printf("Decryption complete.\n");
    }
    else
    {
        printf("Unknown mode: %c\n", mode);
        print_usage(argv[0]);
        return 1;
    }

    return 0;
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rsa.h"
#include "hex_io.h"

void print_usage(const char *prog_name)
{
    printf("Usage:\n");
    printf("  %s generate                    - Generate RSA key pair\n", prog_name);
    printf("  %s encrypt <plaintext> <e> <n> - Encrypt plaintext\n", prog_name);
    printf("  %s decrypt <ciphertext> <d> <n> - Decrypt ciphertext\n", prog_name);
    printf("  %s demo                        - Run a demonstration\n", prog_name);
    printf("\nAll numbers should be in hexadecimal format.\n");
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        print_usage(argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "generate") == 0)
    {
        uint32_t e, d, n;
        rsa_generate(&e, &d, &n);

        printf("RSA Key Generation Complete:\n");
        printf("Public Key (e, n):\n");
        printf("  e = ");
        write_hex_u32(stdout, e);
        printf("  n = ");
        write_hex_u32(stdout, n);
        printf("Private Key (d, n):\n");
        printf("  d = ");
        write_hex_u32(stdout, d);
        printf("  n = ");
        write_hex_u32(stdout, n);
    }
    else if (strcmp(argv[1], "encrypt") == 0)
    {
        if (argc != 5)
        {
            printf("Error: encrypt requires 3 arguments (plaintext, e, n)\n");
            print_usage(argv[0]);
            return 1;
        }

        uint32_t plaintext, e, n;
        sscanf(argv[2], "%x", &plaintext);
        sscanf(argv[3], "%x", &e);
        sscanf(argv[4], "%x", &n);

        uint32_t ciphertext = rsa_encrypt(plaintext, e, n);

        printf("Plaintext:  ");
        write_hex_u32(stdout, plaintext);
        printf("Ciphertext: ");
        write_hex_u32(stdout, ciphertext);
    }
    else if (strcmp(argv[1], "decrypt") == 0)
    {
        if (argc != 5)
        {
            printf("Error: decrypt requires 3 arguments (ciphertext, d, n)\n");
            print_usage(argv[0]);
            return 1;
        }

        uint32_t ciphertext, d, n;
        sscanf(argv[2], "%x", &ciphertext);
        sscanf(argv[3], "%x", &d);
        sscanf(argv[4], "%x", &n);

        uint32_t plaintext = rsa_decrypt(ciphertext, d, n);

        printf("Ciphertext: ");
        write_hex_u32(stdout, ciphertext);
        printf("Plaintext:  ");
        write_hex_u32(stdout, plaintext);
    }
    else if (strcmp(argv[1], "demo") == 0)
    {
        printf("=== Toy RSA Demonstration ===\n\n");

        // Generate keys
        uint32_t e, d, n;
        rsa_generate(&e, &d, &n);

        printf("1. Key Generation:\n");
        printf("   Public exponent (e):  ");
        write_hex_u32(stdout, e);
        printf("   Private exponent (d): ");
        write_hex_u32(stdout, d);
        printf("   Modulus (n):          ");
        write_hex_u32(stdout, n);

        // Test encryption/decryption
        uint32_t original = 0x12345678 % n; // Ensure message is smaller than n
        printf("\n2. Encryption:\n");
        printf("   Original message (M): ");
        write_hex_u32(stdout, original);

        uint32_t encrypted = rsa_encrypt(original, e, n);
        printf("   Encrypted (C = M^e mod n): ");
        write_hex_u32(stdout, encrypted);

        printf("\n3. Decryption:\n");
        uint32_t decrypted = rsa_decrypt(encrypted, d, n);
        printf("   Decrypted (M = C^d mod n): ");
        write_hex_u32(stdout, decrypted);

        // Verify
        printf("\n4. Verification:\n");
        if (original == decrypted)
        {
            printf("   SUCCESS: Original message recovered correctly!\n");
        }
        else
        {
            printf("   FAILURE: Decrypted message does not match original!\n");
        }
    }
    else
    {
        printf("Unknown command: %s\n", argv[1]);
        print_usage(argv[0]);
        return 1;
    }

    return 0;
}

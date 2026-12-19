// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#ifndef PSA_CRYPTO_CONFIG_H
#define PSA_CRYPTO_CONFIG_H

/*
 * TF-PSA-Crypto configuration for xcore (lib_mbedtls).
 *
 * This file takes the place of TF-PSA-Crypto's default psa/crypto_config.h:
 * lib_mbedtls lists its config directory before the TF-PSA-Crypto include
 * directory, so the library and every user of its headers see the same
 * configuration.
 *
 * It enables what a TLS 1.2 / 1.3 client needs for common web servers:
 * ECDHE (X25519, P-256, P-384), ECDSA and RSA (PKCS#1 v1.5 and PSS)
 * signature verification, AES-GCM, ChaCha20-Poly1305 and SHA-2.
 */

#define TF_PSA_CRYPTO_CONFIG_VERSION 0x01000000

/* Algorithms */
#define PSA_WANT_ALG_CHACHA20_POLY1305          1
#define PSA_WANT_ALG_ECDH                       1
#define PSA_WANT_ALG_ECDSA                      1
#define PSA_WANT_ALG_GCM                        1
#define PSA_WANT_ALG_HKDF                       1
#define PSA_WANT_ALG_HKDF_EXTRACT               1
#define PSA_WANT_ALG_HKDF_EXPAND                1
#define PSA_WANT_ALG_HMAC                       1
#define PSA_WANT_ALG_RSA_PKCS1V15_SIGN          1
#define PSA_WANT_ALG_RSA_PSS                    1
#define PSA_WANT_ALG_SHA_256                    1
#define PSA_WANT_ALG_SHA_384                    1
#define PSA_WANT_ALG_SHA_512                    1
#define PSA_WANT_ALG_TLS12_PRF                  1

/* Elliptic curves */
#define PSA_WANT_ECC_MONTGOMERY_255             1
#define PSA_WANT_ECC_SECP_R1_256                1
#define PSA_WANT_ECC_SECP_R1_384                1

/* Key types */
#define PSA_WANT_KEY_TYPE_AES                   1
#define PSA_WANT_KEY_TYPE_CHACHA20              1
#define PSA_WANT_KEY_TYPE_DERIVE                1
#define PSA_WANT_KEY_TYPE_HMAC                  1
#define PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY        1
#define PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_BASIC    1
#define PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT   1
#define PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT   1
#define PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE 1
#define PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY        1
#define PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_BASIC    1   // Required by MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED

/* Platform */
#define MBEDTLS_PLATFORM_C
#define MBEDTLS_PLATFORM_MEMORY             // Allocation from a fixed pool (below)
#define MBEDTLS_MEMORY_BUFFER_ALLOC_C
#define MBEDTLS_PLATFORM_STD_CALLOC mbedtls_xcore_calloc_uninit // Until the pool is set: in a function
#define MBEDTLS_PLATFORM_STD_FREE   mbedtls_xcore_free_uninit   // pointer group, unlike calloc() and free()
#define MBEDTLS_MEMORY_DEBUG                // Peak pool usage, see mbedtls_xcore_heap_usage()
#define MBEDTLS_MEMORY_ALIGN_MULTIPLE   8   // xcore 64-bit loads and stores need 8-byte alignment
#define MBEDTLS_HAVE_TIME
#define MBEDTLS_HAVE_TIME_DATE
#define MBEDTLS_PLATFORM_TIME_MACRO mbedtls_xcore_time // Time from mbedtls_xcore_set_time()
#define MBEDTLS_PLATFORM_MS_TIME_ALT
#define MBEDTLS_PLATFORM_GMTIME_R_ALT
#define MBEDTLS_PLATFORM_ZEROIZE_ALT       // The default uses inline asm that xcc cannot compile

/* Random numbers: entropy from the xcore ring oscillators */
#define MBEDTLS_PSA_CRYPTO_C
#define MBEDTLS_PSA_DRIVER_GET_ENTROPY
#define MBEDTLS_CTR_DRBG_C

/* Encoding and parsing */
#define MBEDTLS_ASN1_PARSE_C
#define MBEDTLS_ASN1_WRITE_C
#define MBEDTLS_BASE64_C
#define MBEDTLS_PEM_PARSE_C
#define MBEDTLS_PK_C
#define MBEDTLS_PK_PARSE_C

/* Size and speed */
#define MBEDTLS_AES_ROM_TABLES
#define MBEDTLS_ECP_NIST_OPTIM
#define MBEDTLS_ECP_WINDOW_SIZE         4
#define MBEDTLS_ECP_FIXED_POINT_OPTIM   1     // Precomputed base point multiples: faster ECDSA and key generation
#define MBEDTLS_MPI_MAX_SIZE            512   // RSA keys up to 4096 bits

/* Self tests, for the lib_mbedtls self-test example */
#define MBEDTLS_SELF_TEST

/* Platform functions in lib_mbedtls (src/mbedtls_xcore.c).
 *
 * mbedtls_time() is a direct call to mbedtls_xcore_time(), not a call through
 * a function pointer. The two allocation functions are the start values of
 * the allocation function pointers in platform.c, until
 * mbedtls_xcore_init() sets the memory pool. */
#include <stddef.h>
#include <time.h>
time_t mbedtls_xcore_time(time_t *timer);
void *mbedtls_xcore_calloc_uninit(size_t n, size_t size);
void mbedtls_xcore_free_uninit(void *ptr);

#endif /* PSA_CRYPTO_CONFIG_H */

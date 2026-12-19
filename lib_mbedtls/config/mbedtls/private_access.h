// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

/*
 * Replacement for TF-PSA-Crypto's mbedtls/private_access.h (lib_mbedtls).
 *
 * TF-PSA-Crypto names private struct members `private_<name>` in code which
 * uses the library, and `<name>` in the library itself. The layout is the
 * same, but the xcore linker checks that the types of a symbol match in
 * every object file, including member names, and rejects the difference
 * (for example for psa_generate_key()).
 *
 * This header, found before the original because lib_mbedtls lists its
 * config directory first, gives private members their plain names
 * everywhere. As in the original, private functions are declared only when
 * MBEDTLS_ALLOW_PRIVATE_ACCESS is defined (as in the library) or when the
 * user defines MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS.
 */

#ifndef TF_PSA_CRYPTO_MBEDTLS_PRIVATE_ACCESS_H
#define TF_PSA_CRYPTO_MBEDTLS_PRIVATE_ACCESS_H

#define MBEDTLS_PRIVATE(member) member

#if defined(MBEDTLS_ALLOW_PRIVATE_ACCESS) && !defined(MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS)
#define MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS
#endif

#endif /* TF_PSA_CRYPTO_MBEDTLS_PRIVATE_ACCESS_H */

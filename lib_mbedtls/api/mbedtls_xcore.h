// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#ifndef MBEDTLS_XCORE_H_
#define MBEDTLS_XCORE_H_

/**
 * \file mbedtls_xcore.h
 * \brief Mbed TLS platform support for xcore.
 *
 * Provides the platform functions Mbed TLS needs: memory from a fixed pool,
 * entropy from the xcore ring oscillators, and the time of day.
 *
 * Mbed TLS keeps its state in global variables, so all calls to Mbed TLS
 * must be made from one thread, on one tile.
 */

#include <stdint.h>
#include <stddef.h>

#ifndef MBEDTLS_XCORE_HEAP_SIZE
/** Size in bytes of the memory pool used by Mbed TLS. */
#define MBEDTLS_XCORE_HEAP_SIZE (96 * 1024)
#endif

#if defined(__XC__)
extern "C" {
#endif

/** Initialise Mbed TLS: the memory pool, the entropy source and the PSA
 *  crypto library (psa_crypto_init()). Call once, before any other Mbed TLS
 *  function. Seeding the random generator takes about 0.2 s.
 *
 *  \returns 0 on success, or a PSA error code.
 */
int mbedtls_xcore_init(void);

/** Set the time of day, for checking the validity dates of certificates.
 *  Until it is set, Mbed TLS sees a time of 0 (1 January 1970) and
 *  certificates are not yet valid.
 *
 *  The time is kept from the reference clock. Call this again at least every
 *  hour, for example after each SNTP update: the time can fall behind if
 *  Mbed TLS does not read it for more than 42 seconds.
 *
 *  \param unix_seconds  Seconds since 1970-01-01 00:00:00 UTC.
 */
void mbedtls_xcore_set_time(uint32_t unix_seconds);

/** Returns non-zero once mbedtls_xcore_set_time() has been called. */
int mbedtls_xcore_time_is_set(void);

/** Get the current and peak use of the Mbed TLS memory pool, in bytes. */
void mbedtls_xcore_heap_usage(size_t *current, size_t *peak);

#if defined(__XC__)
}
#endif

#endif // MBEDTLS_XCORE_H_

// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

/*
 * Mbed TLS platform support for xcore: memory pool, entropy and time.
 */

// mbedtls_sha256() is a private function of TF-PSA-Crypto
#define MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS

#include <string.h>
#include <time.h>
#include <xcore/hwtimer.h>

#include "mbedtls/platform.h"
#include "mbedtls/platform_time.h"
#include "mbedtls/platform_util.h"
#include "mbedtls/memory_buffer_alloc.h"
#include "mbedtls/private/sha256.h"
#include "psa/crypto.h"

#include "random.h"
#include "mbedtls_xcore.h"

#define TICKS_PER_SECOND        (100000000u)
#define TICKS_PER_MS            (100000u)

/*
 * Memory pool
 */
static unsigned char heap[MBEDTLS_XCORE_HEAP_SIZE] __attribute__((aligned(8)));

// Allocation before mbedtls_xcore_init() fails
MBEDTLS_FPTRGROUP("mbedtls_platform_calloc")
void *mbedtls_xcore_calloc_uninit(size_t n, size_t size)
{
  (void)n;
  (void)size;
  return NULL;
}

MBEDTLS_FPTRGROUP("mbedtls_platform_free")
void mbedtls_xcore_free_uninit(void *ptr)
{
  (void)ptr;
}

void mbedtls_xcore_heap_usage(size_t *current, size_t *peak)
{
  size_t blocks;
  mbedtls_memory_buffer_alloc_cur_get(current, &blocks);
  mbedtls_memory_buffer_alloc_max_get(peak, &blocks);
}

/*
 * Entropy
 *
 * The ring oscillators give one raw bit every RANDOM_RO_MIN_TIME_FOR_ONE_BIT
 * reference clock ticks. TF-PSA-Crypto requires every output bit to carry a
 * full bit of entropy, so each 32-byte output block is the SHA-256 hash of
 * ENTROPY_RAW_BITS_PER_BLOCK raw bits: two raw bits per output bit.
 */
#define ENTROPY_BLOCK_BYTES         (32)
#define ENTROPY_RAW_BITS_PER_BLOCK  (2 * 8 * ENTROPY_BLOCK_BYTES)

static int ro_started;

static int ro_get_bit(void)
{
  int bit;
  // A negative value is the time to wait for the next bit
  while ((bit = random_ro_get_bit()) < 0) {
    const uint32_t start = get_reference_time();
    while ((uint32_t)(get_reference_time() - start) < (uint32_t)(-bit)) {
      // busy wait
    }
  }
  return bit;
}

int mbedtls_platform_get_entropy(psa_driver_get_entropy_flags_t flags,
                                 size_t *estimate_bits,
                                 unsigned char *output, size_t output_size)
{
  uint8_t raw[ENTROPY_RAW_BITS_PER_BLOCK / 8];
  uint8_t block[ENTROPY_BLOCK_BYTES];

  if (flags != 0) {
    return PSA_ERROR_NOT_SUPPORTED;
  }
  if (!ro_started) {
    random_ro_init();
    ro_started = 1;
  }

  size_t done = 0;
  while (done < output_size) {
    memset(raw, 0, sizeof(raw));
    for (unsigned i = 0; i < ENTROPY_RAW_BITS_PER_BLOCK; i++) {
      raw[i / 8] |= (uint8_t)(ro_get_bit() << (i % 8));
    }
    if (mbedtls_sha256(raw, sizeof(raw), block, 0) != 0) {
      return PSA_ERROR_INSUFFICIENT_ENTROPY;
    }
    size_t n = output_size - done;
    if (n > sizeof(block)) {
      n = sizeof(block);
    }
    memcpy(output + done, block, n);
    done += n;
  }

  mbedtls_platform_zeroize(raw, sizeof(raw));
  mbedtls_platform_zeroize(block, sizeof(block));
  *estimate_bits = 8 * output_size;
  return 0;
}

/*
 * Time
 *
 * The time is the value from mbedtls_xcore_set_time() plus the time since,
 * measured by the 32-bit reference clock. Elapsed ticks are accumulated on
 * each read, so the clock must be read at least once per wrap (42.9 s) to
 * stay accurate.
 */
static int time_set;
static uint32_t base_seconds;
static uint64_t elapsed_ticks;
static uint32_t last_ticks;

static uint64_t ticks_since_set(void)
{
  const uint32_t now = get_reference_time();
  elapsed_ticks += (uint32_t)(now - last_ticks);
  last_ticks = now;
  return elapsed_ticks;
}

void mbedtls_xcore_set_time(uint32_t unix_seconds)
{
  base_seconds = unix_seconds;
  elapsed_ticks = 0;
  last_ticks = get_reference_time();
  time_set = 1;
}

int mbedtls_xcore_time_is_set(void)
{
  return time_set;
}

time_t mbedtls_xcore_time(time_t *timer)
{
  time_t t = 0;
  if (time_set) {
    t = (time_t)(base_seconds + (uint32_t)(ticks_since_set() / TICKS_PER_SECOND));
  }
  if (timer != NULL) {
    *timer = t;
  }
  return t;
}

mbedtls_ms_time_t mbedtls_ms_time(void)
{
  // Milliseconds since an arbitrary point
  static uint64_t ms_ticks;
  static uint32_t ms_last;
  const uint32_t now = get_reference_time();
  ms_ticks += (uint32_t)(now - ms_last);
  ms_last = now;
  return (mbedtls_ms_time_t)(ms_ticks / TICKS_PER_MS);
}

/* Convert seconds since 1970 to a UTC date (proleptic Gregorian calendar),
 * after Howard Hinnant's civil_from_days algorithm. */
struct tm *mbedtls_platform_gmtime_r(const mbedtls_time_t *tt, struct tm *tm_buf)
{
  const int64_t secs = (int64_t)*tt;
  int64_t days = secs / 86400;
  int64_t rem = secs % 86400;
  if (rem < 0) {
    rem += 86400;
    days -= 1;
  }

  tm_buf->tm_hour = (int)(rem / 3600);
  tm_buf->tm_min = (int)((rem % 3600) / 60);
  tm_buf->tm_sec = (int)(rem % 60);
  tm_buf->tm_wday = (int)((days + 4) % 7 + 7) % 7;  // 1970-01-01 was a Thursday

  const int64_t z = days + 719468;
  const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const int64_t doe = z - era * 146097;
  const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const int64_t mp = (5 * doy + 2) / 153;
  const int64_t d = doy - (153 * mp + 2) / 5 + 1;
  const int64_t m = mp < 10 ? mp + 3 : mp - 9;
  const int64_t y = yoe + era * 400 + (m <= 2);

  tm_buf->tm_year = (int)(y - 1900);
  tm_buf->tm_mon = (int)(m - 1);
  tm_buf->tm_mday = (int)d;
  tm_buf->tm_yday = 0;   // Not used by Mbed TLS
  tm_buf->tm_isdst = 0;
  return tm_buf;
}

/*
 * Zeroisation of secrets. Writing through a volatile pointer cannot be
 * optimised away.
 */
void mbedtls_platform_zeroize(void *buf, size_t len)
{
  volatile unsigned char *p = (volatile unsigned char *)buf;
  while (len-- > 0) {
    *p++ = 0;
  }
}

/*
 * Initialisation
 */
int mbedtls_xcore_init(void)
{
  mbedtls_memory_buffer_alloc_init(heap, sizeof(heap));
  return (int)psa_crypto_init();
}

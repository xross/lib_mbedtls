// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

/*
 * Mbed TLS self tests and benchmarks on xcore.
 *
 * Runs the Mbed TLS self tests for the enabled algorithms, then times the
 * operations a TLS client performs: key agreement (X25519, P-256, P-384),
 * signature verification (ECDSA P-256 and P-384, RSA-2048 PSS) and bulk
 * encryption and hashing.
 */

// The self-test functions are private to Mbed TLS
#define MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS

#include <stdio.h>
#include <string.h>
#include <xcore/hwtimer.h>

#include "mbedtls/build_info.h"
#include "mbedtls/version.h"
#include "mbedtls/private/sha256.h"
#include "mbedtls/private/sha512.h"
#include "mbedtls/private/aes.h"
#include "mbedtls/private/gcm.h"
#include "mbedtls/private/chacha20.h"
#include "mbedtls/private/poly1305.h"
#include "mbedtls/private/chachapoly.h"
#include "mbedtls/private/bignum.h"
#include "mbedtls/private/ecp.h"
#include "mbedtls/private/ctr_drbg.h"
#include "mbedtls/base64.h"
#include "psa/crypto.h"

#include "mbedtls_xcore.h"
#include "rsa_test_vector.h"

#define TICKS_PER_US      (100u)
#define BULK_BYTES        (16 * 1024)
#define REPEATS           (3)

static uint8_t bulk_in[BULK_BYTES];
static uint8_t bulk_out[BULK_BYTES + 16];

static uint32_t now(void)
{
  return get_reference_time();
}

static void print_time(const char *what, uint32_t ticks)
{
  const uint32_t us = ticks / TICKS_PER_US;
  printf("  %-36s %6lu.%03lu ms\n", what, (unsigned long)(us / 1000), (unsigned long)(us % 1000));
}

static void print_rate(const char *what, uint32_t ticks, unsigned bytes)
{
  const uint32_t us = ticks / TICKS_PER_US;
  const uint32_t kb_per_s = (us == 0) ? 0 : (uint32_t)((uint64_t)bytes * 1000000u / 1024u / us);
  printf("  %-36s %6lu.%03lu ms  (%lu KB/s)\n", what, (unsigned long)(us / 1000),
         (unsigned long)(us % 1000), (unsigned long)kb_per_s);
}

/*
 * Self tests
 */
static int report_self_test(const char *name, int ret, uint32_t ticks)
{
  printf("  %-20s %s", name, ret == 0 ? "passed" : "FAILED");
  print_time("", ticks);
  return ret != 0;
}

// Direct calls, not a table of function pointers: the compiler can then
// calculate the stack
#define RUN_SELF_TEST(name, fn)                                   \
  do {                                                            \
    const uint32_t start = now();                                 \
    const int ret = fn(0);                                        \
    failures += report_self_test(name, ret, now() - start);       \
  } while (0)

static int run_self_tests(void)
{
  int failures = 0;
  printf("Self tests\n");
  RUN_SELF_TEST("sha256",            mbedtls_sha256_self_test);
  RUN_SELF_TEST("sha384",            mbedtls_sha384_self_test);
  RUN_SELF_TEST("sha512",            mbedtls_sha512_self_test);
  RUN_SELF_TEST("aes",               mbedtls_aes_self_test);
  RUN_SELF_TEST("gcm",               mbedtls_gcm_self_test);
  RUN_SELF_TEST("chacha20",          mbedtls_chacha20_self_test);
  RUN_SELF_TEST("poly1305",          mbedtls_poly1305_self_test);
  RUN_SELF_TEST("chacha20-poly1305", mbedtls_chachapoly_self_test);
  RUN_SELF_TEST("base64",            mbedtls_base64_self_test);
  RUN_SELF_TEST("mpi",               mbedtls_mpi_self_test);
  RUN_SELF_TEST("ctr_drbg",          mbedtls_ctr_drbg_self_test);
  RUN_SELF_TEST("ecp",               mbedtls_ecp_self_test);
  return failures;
}

/*
 * Key agreement: generate a key pair and agree a secret with a second key,
 * as a TLS client does once per handshake.
 */
static int bench_key_agreement(const char *name, psa_ecc_family_t family, size_t bits)
{
  psa_key_attributes_t attr = PSA_KEY_ATTRIBUTES_INIT;
  psa_key_id_t ours = 0, peer = 0;
  uint8_t peer_pub[PSA_EXPORT_PUBLIC_KEY_MAX_SIZE];
  uint8_t secret[PSA_RAW_KEY_AGREEMENT_OUTPUT_MAX_SIZE];
  size_t peer_pub_len, secret_len;
  psa_status_t status;
  char label[64];

  psa_set_key_type(&attr, PSA_KEY_TYPE_ECC_KEY_PAIR(family));
  psa_set_key_bits(&attr, bits);
  psa_set_key_usage_flags(&attr, PSA_KEY_USAGE_DERIVE);
  psa_set_key_algorithm(&attr, PSA_ALG_ECDH);

  // The peer's key, standing in for the server's share
  status = psa_generate_key(&attr, &peer);
  if (status == PSA_SUCCESS) {
    status = psa_export_public_key(peer, peer_pub, sizeof(peer_pub), &peer_pub_len);
  }

  for (int r = 0; r < REPEATS && status == PSA_SUCCESS; r++) {
    uint8_t our_pub[PSA_EXPORT_PUBLIC_KEY_MAX_SIZE];
    size_t our_pub_len;
    uint32_t start = now();
    status = psa_generate_key(&attr, &ours);
    const uint32_t keygen = now() - start;
    if (status != PSA_SUCCESS) {
      break;
    }
    // Computing the public key to send to the peer is a scalar multiplication
    start = now();
    status = psa_export_public_key(ours, our_pub, sizeof(our_pub), &our_pub_len);
    const uint32_t pubkey = now() - start;
    if (status != PSA_SUCCESS) {
      break;
    }
    start = now();
    status = psa_raw_key_agreement(PSA_ALG_ECDH, ours, peer_pub, peer_pub_len,
                                   secret, sizeof(secret), &secret_len);
    const uint32_t agree = now() - start;
    psa_destroy_key(ours);
    snprintf(label, sizeof(label), "%s key pair", name);
    print_time(label, keygen);
    snprintf(label, sizeof(label), "%s public key", name);
    print_time(label, pubkey);
    snprintf(label, sizeof(label), "%s key agreement", name);
    print_time(label, agree);
    snprintf(label, sizeof(label), "%s total", name);
    print_time(label, keygen + pubkey + agree);
  }
  psa_destroy_key(peer);
  if (status != PSA_SUCCESS) {
    printf("  %s key agreement FAILED (%ld)\n", name, (long)status);
    return 1;
  }
  return 0;
}

/*
 * ECDSA verification
 */
static int bench_ecdsa(const char *name, psa_ecc_family_t family, size_t bits,
                       psa_algorithm_t hash)
{
  psa_key_attributes_t attr = PSA_KEY_ATTRIBUTES_INIT;
  psa_key_id_t key = 0;
  const psa_algorithm_t alg = PSA_ALG_ECDSA(hash);
  uint8_t digest[PSA_HASH_MAX_SIZE];
  uint8_t sig[PSA_SIGNATURE_MAX_SIZE];
  size_t digest_len, sig_len;
  psa_status_t status;
  char label[64];

  psa_set_key_type(&attr, PSA_KEY_TYPE_ECC_KEY_PAIR(family));
  psa_set_key_bits(&attr, bits);
  psa_set_key_usage_flags(&attr, PSA_KEY_USAGE_SIGN_HASH | PSA_KEY_USAGE_VERIFY_HASH);
  psa_set_key_algorithm(&attr, alg);

  status = psa_generate_key(&attr, &key);
  if (status == PSA_SUCCESS) {
    status = psa_hash_compute(hash, (const uint8_t *)rsa_test_message, strlen(rsa_test_message),
                              digest, sizeof(digest), &digest_len);
  }
  if (status == PSA_SUCCESS) {
    status = psa_sign_hash(key, alg, digest, digest_len, sig, sizeof(sig), &sig_len);
  }
  for (int r = 0; r < REPEATS && status == PSA_SUCCESS; r++) {
    const uint32_t start = now();
    status = psa_verify_hash(key, alg, digest, digest_len, sig, sig_len);
    const uint32_t ticks = now() - start;
    snprintf(label, sizeof(label), "%s ECDSA verify", name);
    print_time(label, ticks);
  }
  psa_destroy_key(key);
  if (status != PSA_SUCCESS) {
    printf("  %s ECDSA FAILED (%ld)\n", name, (long)status);
    return 1;
  }
  return 0;
}

/*
 * RSA-2048 PSS verification, as for a server's TLS 1.3 CertificateVerify
 */
static int bench_rsa_pss(void)
{
  psa_key_attributes_t attr = PSA_KEY_ATTRIBUTES_INIT;
  psa_key_id_t key = 0;
  const psa_algorithm_t alg = PSA_ALG_RSA_PSS(PSA_ALG_SHA_256);
  uint8_t digest[PSA_HASH_MAX_SIZE];
  size_t digest_len;
  psa_status_t status;

  psa_set_key_type(&attr, PSA_KEY_TYPE_RSA_PUBLIC_KEY);
  psa_set_key_usage_flags(&attr, PSA_KEY_USAGE_VERIFY_HASH);
  psa_set_key_algorithm(&attr, alg);

  status = psa_import_key(&attr, rsa_test_public_key, sizeof(rsa_test_public_key), &key);
  if (status == PSA_SUCCESS) {
    status = psa_hash_compute(PSA_ALG_SHA_256, (const uint8_t *)rsa_test_message,
                              strlen(rsa_test_message), digest, sizeof(digest), &digest_len);
  }
  for (int r = 0; r < REPEATS && status == PSA_SUCCESS; r++) {
    const uint32_t start = now();
    status = psa_verify_hash(key, alg, digest, digest_len,
                             rsa_test_signature, sizeof(rsa_test_signature));
    print_time("RSA-2048 PSS verify", now() - start);
  }
  psa_destroy_key(key);
  if (status != PSA_SUCCESS) {
    printf("  RSA-2048 PSS verify FAILED (%ld)\n", (long)status);
    return 1;
  }
  return 0;
}

/*
 * Bulk encryption and hashing of BULK_BYTES
 */
static int bench_aead(const char *name, psa_key_type_t type, size_t bits, psa_algorithm_t alg)
{
  psa_key_attributes_t attr = PSA_KEY_ATTRIBUTES_INIT;
  psa_key_id_t key = 0;
  uint8_t nonce[12] = {0};
  size_t out_len;
  psa_status_t status;

  psa_set_key_type(&attr, type);
  psa_set_key_bits(&attr, bits);
  psa_set_key_usage_flags(&attr, PSA_KEY_USAGE_ENCRYPT);
  psa_set_key_algorithm(&attr, alg);

  status = psa_generate_key(&attr, &key);
  if (status == PSA_SUCCESS) {
    const uint32_t start = now();
    status = psa_aead_encrypt(key, alg, nonce, sizeof(nonce), NULL, 0,
                              bulk_in, sizeof(bulk_in), bulk_out, sizeof(bulk_out), &out_len);
    print_rate(name, now() - start, sizeof(bulk_in));
  }
  psa_destroy_key(key);
  if (status != PSA_SUCCESS) {
    printf("  %s FAILED (%ld)\n", name, (long)status);
    return 1;
  }
  return 0;
}

static int bench_hash(const char *name, psa_algorithm_t alg)
{
  uint8_t digest[PSA_HASH_MAX_SIZE];
  size_t digest_len;
  const uint32_t start = now();
  const psa_status_t status = psa_hash_compute(alg, bulk_in, sizeof(bulk_in),
                                               digest, sizeof(digest), &digest_len);
  print_rate(name, now() - start, sizeof(bulk_in));
  return status == PSA_SUCCESS ? 0 : 1;
}

void mbedtls_selftest(void)
{
  int failures = 0;
  size_t heap_now, heap_peak;

  printf("lib_mbedtls self test: %s\n", MBEDTLS_VERSION_STRING_FULL);

  uint32_t start = now();
  const int init = mbedtls_xcore_init();
  printf("mbedtls_xcore_init(): %s", init == 0 ? "OK" : "FAILED");
  print_time("(includes entropy seeding)", now() - start);
  if (init != 0) {
    printf("mbedtls_xcore_init() returned %d\n", init);
    return;
  }

  failures += run_self_tests();

  printf("Key agreement (once per TLS handshake)\n");
  failures += bench_key_agreement("X25519", PSA_ECC_FAMILY_MONTGOMERY, 255);
  failures += bench_key_agreement("P-256", PSA_ECC_FAMILY_SECP_R1, 256);
  failures += bench_key_agreement("P-384", PSA_ECC_FAMILY_SECP_R1, 384);

  printf("Signature verification (certificates and CertificateVerify)\n");
  failures += bench_rsa_pss();
  failures += bench_ecdsa("P-256", PSA_ECC_FAMILY_SECP_R1, 256, PSA_ALG_SHA_256);
  failures += bench_ecdsa("P-384", PSA_ECC_FAMILY_SECP_R1, 384, PSA_ALG_SHA_384);

  printf("Bulk data, %d KB\n", BULK_BYTES / 1024);
  failures += bench_aead("AES-128-GCM encrypt", PSA_KEY_TYPE_AES, 128, PSA_ALG_GCM);
  failures += bench_aead("AES-256-GCM encrypt", PSA_KEY_TYPE_AES, 256, PSA_ALG_GCM);
  failures += bench_aead("ChaCha20-Poly1305 encrypt", PSA_KEY_TYPE_CHACHA20, 256,
                         PSA_ALG_CHACHA20_POLY1305);
  failures += bench_hash("SHA-256", PSA_ALG_SHA_256);
  failures += bench_hash("SHA-384", PSA_ALG_SHA_384);

  mbedtls_xcore_heap_usage(&heap_now, &heap_peak);
  printf("Memory pool: %lu bytes in use, peak %lu of %lu bytes\n",
         (unsigned long)heap_now, (unsigned long)heap_peak, (unsigned long)MBEDTLS_XCORE_HEAP_SIZE);
  printf("%s: %d failure(s)\n", failures == 0 ? "PASS" : "FAIL", failures);
}

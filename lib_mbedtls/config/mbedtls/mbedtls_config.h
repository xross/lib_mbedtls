// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#ifndef MBEDTLS_XCORE_CONFIG_H
#define MBEDTLS_XCORE_CONFIG_H

/*
 * Mbed TLS (TLS and X.509) configuration for xcore (lib_mbedtls).
 *
 * This file takes the place of Mbed TLS's default mbedtls/mbedtls_config.h:
 * lib_mbedtls lists its config directory before the Mbed TLS include
 * directory, so the library and every user of its headers see the same
 * configuration. The cryptography is configured in psa/crypto_config.h.
 *
 * TLS 1.2 and 1.3 client, with server certificate verification and SNI.
 */

#define MBEDTLS_CONFIG_VERSION 0x04000000

/* TLS client */
#define MBEDTLS_SSL_TLS_C
#define MBEDTLS_SSL_CLI_C
#define MBEDTLS_SSL_PROTO_TLS1_2
#define MBEDTLS_SSL_PROTO_TLS1_3
#define MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_EPHEMERAL_ENABLED
#define MBEDTLS_SSL_TLS1_3_COMPATIBILITY_MODE
#define MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED
#define MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED
#define MBEDTLS_SSL_SERVER_NAME_INDICATION
#define MBEDTLS_SSL_EXTENDED_MASTER_SECRET
#define MBEDTLS_SSL_ENCRYPT_THEN_MAC
#define MBEDTLS_SSL_MAX_FRAGMENT_LENGTH
#define MBEDTLS_SSL_ALPN

/* Record buffers. A server may send records of up to 16 KB. */
#define MBEDTLS_SSL_IN_CONTENT_LEN      16384
#define MBEDTLS_SSL_OUT_CONTENT_LEN     4096

/* Certificates */
#define MBEDTLS_X509_USE_C
#define MBEDTLS_X509_CRT_PARSE_C
#define MBEDTLS_X509_RSASSA_PSS_SUPPORT
#define MBEDTLS_SSL_KEEP_PEER_CERTIFICATE   // Required by TLS 1.3

/* Error strings and version information */
#define MBEDTLS_ERROR_C
#define MBEDTLS_VERSION_C

#endif /* MBEDTLS_XCORE_CONFIG_H */

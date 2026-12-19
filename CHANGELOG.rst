lib_mbedtls change log
======================

UNRELEASED
----------

  * Changes to dependencies:

    - lib_random: 1.3.1 -> develop

0.1.0
-----

  * ADDED: Mbed TLS 4.1.2 and TF-PSA-Crypto 1.1.2 as an XCommon CMake module,
    with a TLS 1.2 / 1.3 client configuration
  * ADDED: XCORE platform support: memory pool (8-byte aligned blocks, as
    xcore 64-bit loads and stores need), ring oscillator entropy, time of day
    and zeroisation
  * ADDED: Example app_mbedtls_selftest with self tests and benchmarks

  * Changes to dependencies:

    - lib_random: Added dependency 1.3.1

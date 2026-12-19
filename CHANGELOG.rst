lib_mbedtls change log
======================

UNRELEASED
----------

  * ADDED: Function pointer groups in Mbed TLS and TF-PSA-Crypto, so that the
    compiler calculates the stack of a thread that calls Mbed TLS. CMake
    option MBEDTLS_XCORE_FPTRGROUP_CHECK for a run-time check of the groups
  * CHANGED: Mbed TLS and TF-PSA-Crypto come from the XMOS branches of forks,
    as two submodules. Mbed TLS is built with -Werror=xcore-fptrgroup
  * CHANGED: mbedtls_time() is a direct call to mbedtls_xcore_time(), not a
    call through a function pointer
  * CHANGED: app_mbedtls_selftest calls the self tests directly, not through
    a table of function pointers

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

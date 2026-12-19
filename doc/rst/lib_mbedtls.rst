###############################
lib_mbedtls: Mbed TLS for XCORE
###############################

************
Introduction
************

``lib_mbedtls`` builds Mbed TLS 4.1 LTS and TF-PSA-Crypto as an `XCommon CMake` module, and
provides the platform support they need on XCORE.

*****
Usage
*****

Add ``lib_mbedtls`` to ``APP_DEPENDENT_MODULES``. Call ``mbedtls_xcore_init()`` once before any
other Mbed TLS function, and ``mbedtls_xcore_set_time()`` before verifying certificates. Use the
PSA Crypto API (``psa/crypto.h``) for cryptography and the Mbed TLS API (``mbedtls/ssl.h``) for
TLS. All calls must be made from one thread.

Configuration
=============

The configuration is in ``lib_mbedtls/config``: ``psa/crypto_config.h`` for the cryptography and
``mbedtls/mbedtls_config.h`` for TLS and X.509. These replace the Mbed TLS default files because
the config directory is first in the include path, so the library and every user of its headers
see the same configuration.

``config/mbedtls/private_access.h`` likewise replaces the Mbed TLS header of that name. Mbed TLS
names private struct members differently inside and outside the library; the XCORE linker checks
that the types of symbols match, member names included, so the names are made the same.

Platform support
================

* **Memory**: Mbed TLS allocates from a fixed pool of ``MBEDTLS_XCORE_HEAP_SIZE`` bytes
  (default 96 KB). ``mbedtls_xcore_heap_usage()`` reports the current and peak use.
* **Entropy**: raw bits from the ring oscillators (``lib_random``), two per output bit,
  conditioned with SHA-256.
* **Time**: set with ``mbedtls_xcore_set_time()``, for example from SNTP, and kept from the
  reference clock.
* **Zeroisation**: secrets are cleared through a volatile pointer, as the Mbed TLS default uses
  inline assembly that the XCORE compiler does not support.

Generated files
===============

Mbed TLS generates some source files at build time with Python scripts. They are generated once
by ``tools/generate_files.py`` and kept in ``lib_mbedtls/generated``. Run the script again after
changing the Mbed TLS version.

*******
Example
*******

``examples/app_mbedtls_selftest`` runs the Mbed TLS self tests and times the operations of a TLS
handshake on the XK-EVK-XU316. Results with XTC Tools 15.3.1 at the default clock speed:

.. list-table::
   :header-rows: 1

   * - Operation
     - Time
   * - X25519 key exchange (public key and agreement)
     - 188 ms
   * - P-256 key exchange (public key and agreement)
     - 178 ms
   * - RSA-2048 PSS verify
     - 43 ms
   * - ECDSA P-256 verify
     - 251 ms
   * - ECDSA P-384 verify
     - 535 ms
   * - AES-128-GCM
     - 308 KB/s
   * - ChaCha20-Poly1305
     - 2000 KB/s
   * - SHA-256
     - 1080 KB/s

Tuning
======

Measured with the example on XK-EVK-XU316:

* ``MBEDTLS_ECP_FIXED_POINT_OPTIM`` (enabled): ECDSA verification about 40% faster (P-256 418 to
  251 ms, P-384 931 to 535 ms) for about 6 KB more memory.
* ``-O3`` instead of ``-O2``: under 1% faster, 7 KB more code. Not used. Dual issue is already
  the compiler's default.
* ``MBEDTLS_ECP_WINDOW_SIZE`` 6 instead of 4: no measurable change.
* The p256-m driver for P-256 cannot be used: Mbed TLS 4 does not support a TLS build in which
  some curves (P-256) use a driver and others (P-384, X25519) the built-in code.

The time is spent in the multi-precision arithmetic in C. Assembly for its inner loop
(``MULADDC`` in TF-PSA-Crypto ``bn_mul.h``) using the XS3 long multiply instructions is the
likely next improvement; it needs a change to TF-PSA-Crypto.

*************
API reference
*************

.. doxygenfile:: mbedtls_xcore.h

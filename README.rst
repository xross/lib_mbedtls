:orphan:

###################################
lib_mbedtls: Mbed TLS for XCORE
###################################

:vendor: XMOS
:version: 0.1.0
:scope: Experimental
:description: Mbed TLS 4.1 LTS (TLS, X.509 and TF-PSA-Crypto) as an XCommon CMake module
:category: Networking
:keywords: TLS, cryptography, Mbed TLS, PSA, X.509
:devices: xcore.ai

*******
Summary
*******

``lib_mbedtls`` builds `Mbed TLS <https://www.trustedfirmware.org/projects/mbed-tls/>`_ 4.1 LTS,
with its cryptography library TF-PSA-Crypto, as a module for the `XCommon CMake` build system,
and provides the platform support it needs on XCORE: memory from a fixed pool, entropy from the
ring oscillators, and the time of day.

It is the cryptography and TLS layer for a TLS client such as ``lib_tls``, and can also be used
directly through the PSA Crypto API.

********
Features
********

* Mbed TLS 4.1 LTS (supported until March 2029) and TF-PSA-Crypto 1.1, from pinned Git submodules
* TLS 1.2 and TLS 1.3 client, with server certificate verification and SNI
* Key agreement: X25519, ECDH P-256 and P-384
* Signature verification: RSA (PKCS#1 v1.5 and PSS), ECDSA P-256 and P-384
* AES-GCM, ChaCha20-Poly1305, SHA-256, SHA-384 and SHA-512
* Entropy from the XCORE ring oscillators, conditioned with SHA-256
* Memory allocation from a fixed pool, with peak usage reporting
* Stack size calculated by the compiler: the function pointers of Mbed TLS are in function
  pointer groups
* Self-test and benchmark example for the XK-EVK-XU316

************
Known issues
************

* All calls to Mbed TLS must be made from one thread, on one tile.
* The quality of the ring oscillator entropy has not been characterised, and no continuous
  health tests are run on it.
* The configuration is fixed by ``lib_mbedtls/config``; an application cannot yet change it.
* Seeding the random generator in ``mbedtls_xcore_init()`` takes about 1.3 seconds.

****************
Development repo
****************

* `lib_mbedtls <https://www.github.com/xross/lib_mbedtls>`_ (https://www.github.com/xross/lib_mbedtls)

**************
Required tools
**************

* XMOS XTC Tools: 15.3.1

*********************************
Required libraries (dependencies)
*********************************

* `lib_random <https://www.xmos.com/libraries/lib_random>`_

****************
Third-party code
****************

* Mbed TLS: `Mbed-TLS/mbedtls <https://github.com/Mbed-TLS/mbedtls>`_, version
  ``mbedtls-4.1.2``, in ``third_party/mbedtls``, from branch ``xmos-4.1.2`` of the fork
  `xross/mbedtls <https://github.com/xross/mbedtls>`_.
* TF-PSA-Crypto: `Mbed-TLS/TF-PSA-Crypto <https://github.com/Mbed-TLS/TF-PSA-Crypto>`_, version
  ``tf-psa-crypto-1.1.2``, in ``third_party/tf-psa-crypto``, from branch ``xmos-1.1.2`` of the
  fork `xross/TF-PSA-Crypto <https://github.com/xross/TF-PSA-Crypto>`_. The copy of
  TF-PSA-Crypto in ``third_party/mbedtls/tf-psa-crypto`` is not used.
* The XMOS change on the two fork branches adds function pointer groups only (see the
  user guide). Each changed file has a "Modified by XMOS" line. The forks will move before a
  release.
* Both are under the Apache License 2.0 or GPL-2.0-or-later, at the user's choice; see
  ``third_party/mbedtls/LICENSE`` and ``third_party/tf-psa-crypto/LICENSE``.
* ``lib_mbedtls/generated`` contains source files generated from Mbed TLS by
  ``tools/generate_files.py``, under the Mbed TLS licence.

The files of this library are under the XMOS Public Licence in ``LICENSE.rst``.

*************************
Related application notes
*************************

* None

*******
Support
*******

This package is provided as is and is not supported by XMOS Ltd.

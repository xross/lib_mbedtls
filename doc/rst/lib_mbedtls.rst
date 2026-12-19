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
  reference clock. ``mbedtls_time()`` is a direct call to ``mbedtls_xcore_time()``.
* **Zeroisation**: secrets are cleared through a volatile pointer, as the Mbed TLS default uses
  inline assembly that the XCORE compiler does not support.

Generated files
===============

Mbed TLS generates some source files at build time with Python scripts. They are generated once
by ``tools/generate_files.py`` and kept in ``lib_mbedtls/generated``. Run the script again after
a change to either submodule.

Stack size
==========

Mbed TLS calls through function pointers. The XCORE compiler calculates the stack of such a
call from a *function pointer group*: the set of functions that the pointer can point to. On
the ``xmos-`` branches of the two forks, the macro ``MBEDTLS_FPTRGROUP(name)`` puts each pointer
that is called and each function that it can point to in a group. The compiler then calculates
the stack of a thread that calls Mbed TLS, and the build fails if that stack does not fit.

``lib_mbedtls`` compiles Mbed TLS with ``-Werror=xcore-fptrgroup``, so a call through a pointer
that is not in a group is an error. The compiler does not detect a function that is missing
from its group: the calculated stack is then too small, with no warning. For a test build,
configure the application with ``-DMBEDTLS_XCORE_FPTRGROUP_CHECK=ON``: a call through a pointer
to a function that is not in its group then causes an ``ET_ECALL`` exception.

Callbacks of the application
----------------------------

An application callback given to Mbed TLS must be in the group of the pointer that holds it.
Use the same macro on the definition of the callback::

    MBEDTLS_FPTRGROUP("mbedtls_ssl_bio_send")
    static int my_send(void *ctx, const unsigned char *buf, size_t len)

A function in more than one group has one attribute with a comma-separated list:
``MBEDTLS_FPTRGROUP("group_a,group_b")``.

Groups
------

The table gives the members of each group in this configuration. A change of configuration or
of Mbed TLS version can add members. Find every function whose address is taken in the built
sources and check that each one is in the group of the pointer that it reaches.

.. list-table::
   :header-rows: 1

   * - Group
     - Pointer
     - Members
   * - ``mbedtls_ssl_bio_send``, ``mbedtls_ssl_bio_recv``, ``mbedtls_ssl_bio_recv_timeout``
     - ``mbedtls_ssl_context`` ``f_send``, ``f_recv``, ``f_recv_timeout``
     - Application, from ``mbedtls_ssl_set_bio()``
   * - ``mbedtls_ssl_export_keys``, ``mbedtls_ssl_sni``, ``mbedtls_ssl_set_timer``,
       ``mbedtls_ssl_get_timer``, ``mbedtls_x509_vrfy``, ``mbedtls_x509_crt_ext_cb``
     - Key export, SNI, DTLS timer, certificate verify and certificate extension callbacks
     - Application only; none in the library
   * - ``mbedtls_ssl_update_checksum``
     - ``mbedtls_ssl_handshake_params`` ``update_checksum``
     - ``ssl_update_checksum_start``, ``_sha256``, ``_sha384``
   * - ``mbedtls_ssl_calc_verify``
     - ``mbedtls_ssl_handshake_params`` ``calc_verify``
     - ``ssl_calc_verify_tls_sha256``, ``_sha384``
   * - ``mbedtls_ssl_calc_finished``
     - ``mbedtls_ssl_handshake_params`` ``calc_finished``
     - ``ssl_calc_finished_tls_sha256``, ``_sha384``
   * - ``mbedtls_ssl_tls_prf``
     - ``mbedtls_ssl_handshake_params`` ``tls_prf``; local and parameter in ``ssl_tls.c``
     - ``tls_prf_sha256``, ``tls_prf_sha384``
   * - ``mbedtls_f_rng``
     - Parameter ``f_rng`` of the functions that call it (``bignum_core.c``, ``rsa.c``)
     - ``mbedtls_psa_get_random``; self tests: ``myrand``, ``self_test_rng``
   * - ``mbedtls_ctr_drbg_f_entropy``
     - ``mbedtls_ctr_drbg_context`` ``f_entropy``
     - ``mbedtls_entropy_func``; self test: ``ctr_drbg_self_test_entropy``
   * - ``mbedtls_entropy_f_source``
     - ``mbedtls_entropy_source_state`` ``f_source``
     - ``mbedtls_entropy_poll_platform``; self test: ``entropy_dummy_source``
   * - ``mbedtls_psa_entropy_init``, ``mbedtls_psa_entropy_free``
     - ``mbedtls_psa_random_context_t`` ``entropy_init``, ``entropy_free``
     - ``mbedtls_entropy_init``, ``mbedtls_entropy_free``
   * - ``mbedtls_ecp_modp``
     - ``mbedtls_ecp_group`` ``modp``
     - ``ecp_mod_p255``, ``p256``, ``p384`` (and ``p521``, ``p448``, ``p256k1`` if enabled)
   * - ``mbedtls_psa_err_fallback``
     - Parameter ``fallback_f`` of ``psa_status_to_mbedtls()``
     - ``psa_generic_status_to_mbedtls``, ``psa_pk_status_to_mbedtls``
   * - ``mbedtls_pk_can_do``, ``mbedtls_pk_verify``, ``mbedtls_pk_sign``
     - ``mbedtls_pk_info_t`` ``can_do``, ``verify_func``, ``sign_func``
     - The functions in the ``mbedtls_pk_info_t`` tables of ``pk_wrap.c``
   * - ``mbedtls_platform_calloc``, ``mbedtls_platform_free``
     - Static pointers in ``platform.c``
     - ``buffer_alloc_calloc``, ``buffer_alloc_free``; start values
       ``mbedtls_xcore_calloc_uninit``, ``mbedtls_xcore_free_uninit``
   * - ``mbedtls_asn1_seq_cb``
     - Parameter ``cb`` of ``mbedtls_asn1_traverse_sequence_of()``
     - ``asn1_get_sequence_of_cb``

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

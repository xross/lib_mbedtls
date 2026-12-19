set(LIB_NAME                lib_mbedtls)

set(LIB_VERSION             0.1.0)

# Mbed TLS and TF-PSA-Crypto are git submodules of this repository. Their
# XMOS branches add function pointer groups for stack calculation. The copy of
# TF-PSA-Crypto nested in Mbed TLS is not used. Paths are relative to this
# directory.
set(MBEDTLS_DIR             ../third_party/mbedtls)
set(TF_PSA_CRYPTO_DIR       ../third_party/tf-psa-crypto)

if(NOT EXISTS ${CMAKE_CURRENT_LIST_DIR}/${MBEDTLS_DIR}/library/ssl_tls.c OR
   NOT EXISTS ${CMAKE_CURRENT_LIST_DIR}/${TF_PSA_CRYPTO_DIR}/core/psa_crypto.c)
    message(FATAL_ERROR "lib_mbedtls: Mbed TLS or TF-PSA-Crypto is missing from third_party. Run "
                        "\"git submodule update --init --recursive\" in the lib_mbedtls repository.")
endif()

# The config directory comes first so that its mbedtls/mbedtls_config.h and
# psa/crypto_config.h are used in place of the Mbed TLS defaults, by the
# library and by its users.
set(LIB_INCLUDES            config
                            api
                            generated/mbedtls/library
                            generated/tf-psa-crypto/core
                            ${MBEDTLS_DIR}/include
                            ${TF_PSA_CRYPTO_DIR}/include
                            ${TF_PSA_CRYPTO_DIR}/drivers/builtin/include
                            ${TF_PSA_CRYPTO_DIR}/drivers/everest/include
                            ${TF_PSA_CRYPTO_DIR}/drivers/p256-m
                            ${MBEDTLS_DIR}/library
                            ${TF_PSA_CRYPTO_DIR}/core
                            ${TF_PSA_CRYPTO_DIR}/dispatch
                            ${TF_PSA_CRYPTO_DIR}/extras
                            ${TF_PSA_CRYPTO_DIR}/platform
                            ${TF_PSA_CRYPTO_DIR}/utilities
                            ${TF_PSA_CRYPTO_DIR}/drivers/builtin/src)

# The same source directories as the upstream CMake build. Modules which are
# disabled in the configuration compile to nothing.
file(GLOB MBEDTLS_C_SRCS RELATIVE ${CMAKE_CURRENT_LIST_DIR}
     ${CMAKE_CURRENT_LIST_DIR}/${MBEDTLS_DIR}/library/*.c
     ${CMAKE_CURRENT_LIST_DIR}/${TF_PSA_CRYPTO_DIR}/core/*.c
     ${CMAKE_CURRENT_LIST_DIR}/${TF_PSA_CRYPTO_DIR}/drivers/builtin/src/*.c
     ${CMAKE_CURRENT_LIST_DIR}/${TF_PSA_CRYPTO_DIR}/platform/*.c
     ${CMAKE_CURRENT_LIST_DIR}/${TF_PSA_CRYPTO_DIR}/utilities/*.c
     ${CMAKE_CURRENT_LIST_DIR}/${TF_PSA_CRYPTO_DIR}/extras/*.c
     ${CMAKE_CURRENT_LIST_DIR}/generated/mbedtls/library/*.c
     ${CMAKE_CURRENT_LIST_DIR}/generated/tf-psa-crypto/core/*.c)

# Not used on xcore: BSD sockets and file storage
list(FILTER MBEDTLS_C_SRCS EXCLUDE REGEX "/(net_sockets|timing|psa_its_file)\\.c$")

set(LIB_C_SRCS              src/mbedtls_xcore.c
                            ${MBEDTLS_C_SRCS})

set(LIB_DEPENDENT_MODULES   "lib_random(develop)")

# Mbed TLS calls through function pointers. Each pointer and each function
# that it can point to is in a function pointer group, so that the compiler
# can calculate the stack. A call through a pointer that is not in a group is
# an error. See doc/rst/lib_mbedtls.rst.
set(LIB_COMPILER_FLAGS      -g
                            -O2
                            -Werror=xcore-fptrgroup)

# For tests: a call through a pointer to a function that is not in the
# group of the pointer causes an exception.
if(MBEDTLS_XCORE_FPTRGROUP_CHECK)
    list(APPEND LIB_COMPILER_FLAGS -DMBEDTLS_XCORE_FPTRGROUP_CHECK)
endif()

XMOS_REGISTER_MODULE()

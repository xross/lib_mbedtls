// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#include <platform.h>

extern "C" {
void mbedtls_selftest(void);
}

int main(void)
{
  par {
    on tile[0]: mbedtls_selftest();
  }
  return 0;
}

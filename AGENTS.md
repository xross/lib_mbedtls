# XMOS Library Agent Guidance

Before making changes, read the repository-specific guidance below and the
[XMOS agent instructions](https://github.com/xmos/xskills/blob/main/AGENTS.md).
Follow the central instructions to identify and consult relevant xskills guidance.

If central guidance is inaccessible, use this repository's README and relevant
documentation, preserve existing APIs and compatibility requirements, and report
the access limitation and any material verification gaps.

## Repository-Specific Guidance

<!--
Add only information an agent needs that this repository's README and
documentation do not already cover. Link to that documentation rather than
repeating it, and do not duplicate shared xskills instructions. Leave this
section empty if there is nothing to add.
-->

- `third_party/mbedtls` and `third_party/tf-psa-crypto` are pinned submodules
  from forks (branches `xmos-4.1.2` and `xmos-1.1.2`). Change them only on those
  branches, in the forks, and only for XCORE annotations guarded by
  `__xcore__`. The copy of TF-PSA-Crypto nested in Mbed TLS is not built. After
  changing either submodule, run `tools/generate_files.py` and commit
  `lib_mbedtls/generated`.
- `lib_mbedtls/config/` replaces Mbed TLS headers by include order; keep it
  first in `LIB_INCLUDES`.

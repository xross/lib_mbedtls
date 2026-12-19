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

- Do not modify `third_party/`: Mbed TLS is a pinned submodule. After changing
  its version, run `tools/generate_files.py` and commit `lib_mbedtls/generated`.
- `lib_mbedtls/config/` replaces Mbed TLS headers by include order; keep it
  first in `LIB_INCLUDES`.

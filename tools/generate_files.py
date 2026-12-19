#!/usr/bin/env python3
# Copyright 2026 XMOS LIMITED.
# This Software is subject to the terms of the XMOS Public Licence: Version 1.
"""
Generate the Mbed TLS and TF-PSA-Crypto source files which a git checkout
does not contain, and copy them into lib_mbedtls/generated.

Mbed TLS generates these files at build time with Python scripts, which
XCommon CMake does not run. Run this script again after changing the version
of third_party/mbedtls or third_party/tf-psa-crypto, and commit the result.

The generation runs on a temporary copy of the Mbed TLS tree, in which
third_party/tf-psa-crypto replaces the copy of TF-PSA-Crypto nested in Mbed
TLS: the files are generated from the sources that lib_mbedtls builds. The
submodules are not modified. It needs the Python packages in
third_party/mbedtls/scripts/basic.requirements.txt (Jinja2, jsonschema):

    python3 -m venv .venv
    .venv/bin/pip install -r third_party/mbedtls/scripts/basic.requirements.txt
    .venv/bin/python tools/generate_files.py
"""

import pathlib
import shutil
import subprocess
import sys
import tempfile

REPO_DIR = pathlib.Path(__file__).resolve().parent.parent
MBEDTLS_DIR = REPO_DIR / "third_party" / "mbedtls"
TF_PSA_CRYPTO_DIR = REPO_DIR / "third_party" / "tf-psa-crypto"
OUTPUT_DIR = REPO_DIR / "lib_mbedtls" / "generated"

# Generated files that are part of the libraries (the rest are test data).
# Paths are relative to each project's root.
LIBRARY_FILES = {
    "mbedtls": [
        "library/error.c",
        "library/version_features.c",
        "library/ssl_debug_helpers_generated.c",
        "library/mbedtls_config_check_before.h",
        "library/mbedtls_config_check_user.h",
        "library/mbedtls_config_check_final.h",
    ],
    "tf-psa-crypto": [
        "core/psa_crypto_driver_wrappers.h",
        "core/psa_crypto_driver_wrappers_no_static.c",
        "core/tf_psa_crypto_config_check_before.h",
        "core/tf_psa_crypto_config_check_user.h",
        "core/tf_psa_crypto_config_check_final.h",
    ],
}


def generate(project_root: pathlib.Path) -> None:
    script = project_root / "framework" / "scripts" / "make_generated_files.py"
    print(f"Generating files in {project_root.name}")
    subprocess.run([sys.executable, str(script)], cwd=project_root, check=True)


def main() -> None:
    for submodule in (MBEDTLS_DIR / "framework", TF_PSA_CRYPTO_DIR / "framework"):
        if not (submodule / "scripts").is_dir():
            sys.exit("error: a submodule is missing. Run \"git submodule update --init --recursive\".")

    with tempfile.TemporaryDirectory() as tmp:
        tree = pathlib.Path(tmp) / "mbedtls"
        ignore = shutil.ignore_patterns(".git")
        shutil.copytree(MBEDTLS_DIR, tree, ignore=ignore)
        shutil.rmtree(tree / "tf-psa-crypto")
        shutil.copytree(TF_PSA_CRYPTO_DIR, tree / "tf-psa-crypto", ignore=ignore)
        roots = {"mbedtls": tree, "tf-psa-crypto": tree / "tf-psa-crypto"}

        generate(roots["tf-psa-crypto"])
        generate(roots["mbedtls"])

        if OUTPUT_DIR.exists():
            shutil.rmtree(OUTPUT_DIR)
        for project, files in LIBRARY_FILES.items():
            for name in files:
                src = roots[project] / name
                dst = OUTPUT_DIR / project / name
                dst.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(src, dst)
                print(f"  {project}/{name}")

    print(f"Generated files written to {OUTPUT_DIR}")


if __name__ == "__main__":
    main()

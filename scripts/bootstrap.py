#!/usr/bin/env python3
"""Fetch the ST vendor code as git submodules, pinned to tested tags.

Run once after cloning (and again after changing a pin below):

    python scripts/bootstrap.py

First run adds the submodules; commit the result (.gitmodules + vendor/).
Later clones get them with:  git submodule update --init
"""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# (path, url, tag). Tags were the latest on GitHub on 2026-11-27.
VENDOR = [
    ("vendor/cmsis-core",           "https://github.com/STMicroelectronics/cmsis-core.git",           "v5.9.0_20250520"),
    ("vendor/cmsis-device-g0",      "https://github.com/STMicroelectronics/cmsis-device-g0.git",      "v1.4.5"),
    ("vendor/stm32g0xx-hal-driver", "https://github.com/STMicroelectronics/stm32g0xx-hal-driver.git", "v1.4.7"),
    ("vendor/cmsis-device-c0",      "https://github.com/STMicroelectronics/cmsis-device-c0.git",      "v1.4.1"),
    ("vendor/stm32c0xx-hal-driver", "https://github.com/STMicroelectronics/stm32c0xx-hal-driver.git", "v1.4.1"),
]


def git(*args, cwd=ROOT):
    print("+ git " + " ".join(args))
    subprocess.run(["git", *args], cwd=cwd, check=True)


def registered(path):
    gm = ROOT / ".gitmodules"
    return gm.exists() and f'path = {path}' in gm.read_text()


def main():
    for path, url, tag in VENDOR:
        full = ROOT / path
        if registered(path):
            git("submodule", "update", "--init", path)
        else:
            git("submodule", "add", url, path)
        git("fetch", "--tags", "--quiet", cwd=full)
        git("checkout", "--quiet", tag, cwd=full)
    print("\nVendor code ready. If this was the first run, commit .gitmodules and vendor/.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

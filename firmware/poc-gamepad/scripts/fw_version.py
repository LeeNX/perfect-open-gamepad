# SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
# SPDX-License-Identifier: GPL-3.0-or-later

# PlatformIO pre-build script: stamps the firmware with its git version
# (git describe), as POC_FW_VERSION. Builds outside a git checkout get "unknown".
# Set POG_FW_VERSION in the environment to override it (e.g. for test images).
# The version is part of the firmware's identity marker (see src/fw_update.h).
# Also stamps POC_FW_BCD, the last release as USB's bcdDevice (see release_bcd).

import os
import re
import subprocess

Import("env")  # noqa: F821  (provided by PlatformIO's SCons environment)


def git_version() -> str:
    if os.environ.get("POG_FW_VERSION"):
        return clean(os.environ["POG_FW_VERSION"])
    try:
        out = subprocess.run(
            ["git", "describe", "--tags", "--always", "--dirty"],
            capture_output=True,
            text=True,
            check=True,
            cwd=env.subst("$PROJECT_DIR"),  # noqa: F821
        )
        version = out.stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        return "unknown"
    return clean(version)


def clean(version: str) -> str:
    # One token: no spaces or ':' (the marker's field separator).
    return "".join(ch if ch.isalnum() or ch in "-._+" else "_" for ch in version)[:40] or "unknown"


def release_bcd() -> int:
    """The last release tag (vMAJOR.MINOR.PATCH) as USB's bcdDevice, 0xJJMN:
    major in two BCD digits, minor and patch in one each (9 at most).
    Builds between releases carry the last release's number; 0 with no tag."""
    try:
        out = subprocess.run(
            ["git", "describe", "--tags", "--abbrev=0", "--match", "v[0-9]*"],
            capture_output=True,
            text=True,
            check=True,
            cwd=env.subst("$PROJECT_DIR"),  # noqa: F821
        )
    except (OSError, subprocess.CalledProcessError):
        return 0
    m = re.match(r"v(\d+)\.(\d+)\.(\d+)", out.stdout.strip())
    if not m:
        return 0
    major, minor, patch = (int(g) for g in m.groups())
    major = min(major, 99)
    return ((major // 10) << 12) | ((major % 10) << 8) | (min(minor, 9) << 4) | min(patch, 9)


version = git_version()
bcd = release_bcd()
env.Append(CPPDEFINES=[("POC_FW_VERSION", env.StringifyMacro(version)), ("POC_FW_BCD", f"0x{bcd:04x}")])  # noqa: F821
print(f"Firmware version: {version} (USB bcdDevice 0x{bcd:04x})")

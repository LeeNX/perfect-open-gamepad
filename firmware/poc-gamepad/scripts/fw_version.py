# SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
# SPDX-License-Identifier: GPL-3.0-or-later

# PlatformIO pre-build script: stamps the firmware with its git version
# (git describe), as POC_FW_VERSION. Builds outside a git checkout get "unknown".
# Set POG_FW_VERSION in the environment to override it (e.g. for test images).
# The version is part of the firmware's identity marker (see src/fw_update.h).

import os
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


version = git_version()
env.Append(CPPDEFINES=[("POC_FW_VERSION", env.StringifyMacro(version))])  # noqa: F821
print(f"Firmware version: {version}")

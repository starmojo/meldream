#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the build CLI with mocked hardware tools and SDK files."""
import importlib.util
import os
from pathlib import Path
import sys
import tempfile
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import fm1_install

with tempfile.TemporaryDirectory(prefix="meldream-build-") as temp:
    for board, model, identity in (
        ("fm1", "pro", "FM-1_735001"),
        ("smk37", "pro", "SMK-37 Pro_735001"),
        ("smk37", "elite", "SMK-37 Elite_735001"),
        ("smk37", "mke", "MKE-P37_735001"),
    ):
        for version in (None, "1.2.3-beta"):
            spec = importlib.util.spec_from_file_location("meldream_build", ROOT / "tools/build.py")
            build = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(build)
            raw = build.fm1pkg_make.ufw(b"flash", b"loader", identity)
            assert fm1_install.product_of(raw) == identity
            assert not fm1_install.package_damage(fm1_install.logical_image(raw))
            out = Path(temp) / (board + model + (version or "dev"))
            args = ["build.py", "--board", board, "--model", model]
            if version:
                args += ["--release", version]
            with patch.object(sys, "argv", args), patch.dict(os.environ, {"BOARD": board, "MODEL": model}), \
                    patch.object(build, "OUT", out), patch.object(build, "SDK_SHA256", {}), \
                    patch.object(build, "build_loader", return_value=b"loader"), \
                    patch.object(build, "build_app", return_value=(b"app", "", "", "")), \
                    patch.object(build, "check", return_value=([], [])), \
                    patch.object(build, "mmio_check", return_value=[]), \
                    patch.object(build.fm1pkg_make, "flash_image", return_value=b"flash"), \
                    patch.object(build.fm1pkg_make, "ufw", return_value=b"package") as ufw:
                assert build.main() == 0
                assert build.PRODUCT == identity and build.VERSION == version
                assert build.DATA_FAMILY == "MELDREM"
                assert ufw.call_args.args[-1] == identity
                suffix = "" if board == "fm1" else "-smk37" + ("" if model == "pro" else "-" + model)
                filename = "meldream" + ("-" + version if version else "") + suffix + ".fwsc"
                assert (out / filename).read_bytes() == b"package"
print("Build: fixed identities, version labels and filenames for all four models: OK")

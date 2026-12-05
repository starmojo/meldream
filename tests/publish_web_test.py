#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Publication checks using temporary assets and mocked package decoding."""
import hashlib
import json
from pathlib import Path
import sys
import tempfile
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import publish_web as pub


with tempfile.TemporaryDirectory(prefix="meldream-publish-") as temp:
    root = Path(temp)
    emu = root / "build/emu"
    emu.mkdir(parents=True)
    (emu / "img").mkdir()
    for name in ("mel.wasm", "mel-smk37.wasm", "worklet.js", "tunnel-theme.css"):
        (emu / name).write_bytes(name.encode())
    for name in ("index.html", "smk37.html"):
        (emu / name).write_text('<head><link href="tunnel-theme.css"></head>ñ', encoding="utf-8")
    (root / "web/site/style").mkdir(parents=True)
    (root / "web/site/style/mel.css").write_text("body { font-family: system-ui; }", encoding="utf-8")
    (root / "CHANGELOG.md").write_text("# Changelog\n\n## 1.0.0\n", encoding="utf-8")
    installer = root / "web/install"
    installer.mkdir()
    (installer / "index.html").write_text('<head></head><script src="install.js"></script>ñ', encoding="utf-8")
    for name in ("install.js", "fm1ota.js", "fm1pkg.js"):
        (installer / name).write_text('import { x } from "./fm1ota.js"; // ñ', encoding="utf-8")
    packages = []
    products = {}
    for key, identity in pub.KEYS.items():
        package = root / pub.FILES[key]
        package.write_bytes(identity.encode())
        packages.append(package)
        products[package] = identity
    site = root / "site"
    args = ["publish_web.py", str(site), "--install-from", str(installer),
            "--fwsc", *map(str, packages), "--version", "1.2"]
    with patch.object(pub, "SRC", root), patch.object(sys, "argv", args), \
            patch.object(pub.fm1_install, "load_package", side_effect=lambda f, _: (products[f], b"image")), \
            patch.object(pub.fm1_install, "package_damage", return_value=None):
        pub.main()
        assert (site / "tunnel-theme.css").read_bytes() == (emu / "tunnel-theme.css").read_bytes()
        assert (site / "changelog.md").read_bytes() == (root / "CHANGELOG.md").read_bytes()
        style_tag = hashlib.sha256((root / "web/site/style/mel.css").read_bytes()).hexdigest()[:10]
        for path in ("index.html", "smk37.html", "install/index.html"):
            assert f"style/mel.css?v={style_tag}" in (site / path).read_text(encoding="utf-8")
        assert "ñ" in (site / "install/index.html").read_text(encoding="utf-8")
        assert "?v=" in (site / "install/install.js").read_text(encoding="utf-8")
        meta = json.loads((site / "install/meldream.json").read_text(encoding="utf-8"))
        assert meta["version"] == "1.2" and set(meta["packages"]) == set(pub.KEYS)
        for key, package in zip(pub.KEYS, packages):
            assert meta["packages"][key] == {
                "file": pub.FILES[key], "product": pub.KEYS[key],
                "sha256": hashlib.sha256(package.read_bytes()).hexdigest(),
            }
        for bad in ("FM-1_950", "FM-1_7350010", "SMK-37 Pro_450"):
            products[packages[0]] = bad
            try:
                pub.main()
            except SystemExit as error:
                assert "not a whole Meldream package" in str(error)
            else:
                raise AssertionError(f"accepted {bad}")
print("Publication: theme, UTF-8, manifest, all models and legacy rejection: OK")

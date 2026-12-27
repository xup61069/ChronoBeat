"""Assemble one self-contained native module for HotFX write_module."""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
out = root / "dist/chronobeat_v2.cpp"
out.parent.mkdir(exist_ok=True)
parts = ['// chronobeat_v2.cpp', '#include "effect_api.h"']
for name in ("ChronoParams.h", "RenderCore.h", "HotFX.inl"):
    source = (root / "src" / name).read_text(encoding="utf-8")
    if name == "RenderCore.h":
        source = source.replace('#include "Styles.h"', (root / "src/Styles.h").read_text(encoding="utf-8"))
    parts.extend(line for line in source.splitlines()
                 if line not in ('#pragma once', '#include "ChronoParams.h"'))
out.write_text("\n".join(parts) + "\n", encoding="utf-8")

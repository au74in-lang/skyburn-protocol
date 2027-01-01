# Write Content/Models/MANIFEST.txt after generators run.
from __future__ import annotations

import os

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
MODELS = os.path.join(ROOT, "Content", "Models")
OUT = os.path.join(MODELS, "MANIFEST.txt")


def main():
    lines = ["Skyburn Protocol Models export manifest", ""]
    for dirpath, _, filenames in os.walk(MODELS):
        for name in sorted(filenames):
            if name in {".gitkeep", "MANIFEST.txt"}:
                continue
            path = os.path.join(dirpath, name)
            rel = os.path.relpath(path, MODELS)
            lines.append(f"{os.path.getsize(path):10d}  {rel}")
    with open(OUT, "w", encoding="utf-8") as handle:
        handle.write("\n".join(lines) + "\n")
    print("Wrote", OUT)


if __name__ == "__main__":
    main()

# Rebuild every Models-team source mesh.
# blender --background --python Tools/Blender/generate_all.py

from __future__ import annotations

import os
import runpy
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)


def run(script):
    print("===", script, "===")
    runpy.run_path(os.path.join(SCRIPT_DIR, script), run_name="__main__")


def main():
    run("generate_ships.py")
    run("generate_props.py")
    run("generate_weapons.py")
    run("generate_characters.py")
    print("All Skyburn Protocol model generators finished.")


if __name__ == "__main__":
    main()

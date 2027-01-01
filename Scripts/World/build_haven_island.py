# Thin launcher so the Haven island generator can be run from Scripts/World.
# The real script lives at Content/Python/build_haven_island.py.

import os
import runpy
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TARGET = os.path.abspath(os.path.join(HERE, "..", "..", "Content", "Python", "build_haven_island.py"))

if not os.path.isfile(TARGET):
    sys.stderr.write("Missing generator: %s\n" % TARGET)
    sys.exit(1)

sys.argv[0] = TARGET
runpy.run_path(TARGET, run_name="__main__")

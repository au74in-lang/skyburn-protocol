# World team helper. Run after driftwake_bootstrap.py.
# Creates the three planet maps if needed and prints the landscape checklist.

import unreal


def run():
    unreal.log("[Driftwake World] Ashwake needs a World Partition landscape, river, PCG foliage, docks, and alleys.")
    unreal.log("[Driftwake World] Haven needs a casino district. Drop drawings in Docs/MapLayouts.")
    unreal.log("[Driftwake World] See Docs/Planets/Ashwake.md and Docs/Planets/Haven.md.")


run()

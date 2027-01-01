# Isometric landscapes (draft)

Scripts that rendered `data/Images/Surfaces/Isometric`, kept as a reference for an implementation in the game. Their paths still belong to the machine they ran on.

- `dumpmatch.cpp` writes the planet maps of matches with seed 20261227 and each home biome.
- `bake.py` renders each map with `iso.py` (needs numpy, scipy, Pillow and opencv-python-headless) from 1K ground textures of ambientCG (CC0). The file name is a hash of the map, see `Renderer::landscapeOf`.

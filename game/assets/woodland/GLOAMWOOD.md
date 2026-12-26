# Gloamwood district

The Gloamwood occupies the northeast road district at `x >= 512`, `y <= 256`.
It is part of the existing 768×768 world, so old saves and world coordinates do
not need another migration. Existing roads connect it to the central woodland.

Three dark pine silhouettes, a blackwood dead tree, teal-stemmed mushrooms and
a rune waystone give the district its own visual identity. The pines retain the
yew tier and stump; blackwood retains the normal-tree tier and stump. Their
collisions use the same narrow base footprint as the trees they replace.

The existing east rat and grizzly encounters cause combat-focused heroes to
travel through the district. The waystone at `(584,112)` is its named landmark.
A shared bank chest stands beside the western district road at `(552,210)`;
the other two chests remain in the original woodland.

Run the following after source-art or placement changes:

```sh
python3 tools/prepare_gloamwood_assets.py
python3 tools/build_gloamwood_region.py
python3 tools/generate_woodland_header.py
python3 tools/render_woodland_map.py
pio run
```

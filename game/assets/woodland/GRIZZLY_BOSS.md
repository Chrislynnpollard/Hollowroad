# Great grizzly boss

The first boss is a 48×48 quadrupedal brown grizzly placed on the northern perimeter road at (584,72), near the mossy rune landmark. It has four directions with idle, alternate walk and paw-swipe poses. The source sheet is `source/grizzly_boss_source.png`; `tools/prepare_grizzly_assets.py` produces twelve native PNG and indexed8 frames with a shared [24,46] foot pivot and locked 64-color palette.

The grizzly starts five levels above the hero's strongest combat skill, has `45 + level×3` hitpoints, moves at 9 pixels per second while chasing, and attacks from 24 pixels every 2.1 seconds. A successful maul deals `4 + level/3` damage and retains at least 40% hit chance after level and shield calculations, making an unprepared approach lethal. Its activation radius is 52 pixels and leash radius is 96. It returns at 7 pixels per second and respawns after three minutes.

Defeating it drops 70–110 gold, one health potion and one strength potion. Its larger 36-pixel boss health bar appears above the sprite when engaged or damaged.

## Dark cave grizzly

The Gloam Tunnels can contain a charcoal-coated grizzly in the large eastern
chamber at `(648,344)`. Each eligible encounter roll has a 35% chance to place
it. The result persists while the hero leaves and returns, and another roll is
locked for ten minutes after either an absent roll or a defeat. This prevents
door hopping from forcing the rare encounter.

The cave bear starts nine levels above the hero's strongest combat skill, is
capped at level 40, has `70 + level×4` hitpoints, and hits for up to
`7 + level/2`. It attacks faster and more accurately than the brown grizzly,
but chases at only 7 pixels per second and respects the cave collision grid.
Defeating it immediately awards 120–180 gold, up to two health potions and one
strength potion, plus additional combat and hitpoint XP. It cannot leave its
chamber network because its leash is centered on the den.

`source/dark_grizzly_source.png` contains its twelve source poses.
`tools/prepare_grizzly_assets.py` exports both bears into independent 48×48
palette-locked sprite sets and previews. The development companion exposes its
activation radius through the cave Encounters overlay.

The built-in image generator created the source sheet using the original style anchor and asset catalog as references. The prompt requested exactly twelve isolated transparent poses in a 4×3 grid: south, west, east and north columns; idle, walk and swipe rows; natural heavy quadrupedal anatomy; muted brown locked-style pixel art; no equipment, scenery, text, gradients or antialiasing.

The built-in image generator also derived the dark variation from the original
grizzly sheet, preserving the same grid and poses while requesting near-black
charcoal-brown fur, restrained gray-brown highlights, scars, amber eyes and
clear readability against black cave darkness.

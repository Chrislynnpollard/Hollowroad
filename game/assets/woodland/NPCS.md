# Settlement population — 2026-12-18

`src/settlement_npcs.h` authors 26 named locals plus two generic shop customer
roles. They supplement the three existing walking Mossgate residents, the
merchants and bank teller. The new actors stand at authored social/work spots
and turn toward nearby heroes; they do not have simulated jobs or daily routes.

- Home: Edda the woodworker, Pip the courier, Nell the gatherer; Moss and Lark inside.
- Oldwood: Orin outside; Hett and Tobin at the inn.
- Fernwater: Wren at the crossing; Anwen and Reed at the inn.
- Sunward: Ada near the smallholding.
- Stonebloom and Old Quarry: Dain and Bram near their workshops.
- Mossgate Farmsteads: Tess the farmhand.
- Mossgate square: Mina, Jory, Sera, Hale, Iona and Fenn, alongside Rowan, Bess and Alden.
- Mossgate inn: Una, Ellis and Cora. Bank: Len and Bryn.
- Other shops: a shop hand and a visiting wayfarer.

Enter/E talks to a nearby resident. Each has two short lines, alternating on
interaction; names and roles appear in the message. Existing service counters,
entrances, ladders, campfire and crafting actions retain priority. Quiet ambient
conversation has a 45-real-second cooldown per hero and is suppressed during
combat, existing messages, menus, banking and inn rest. Conversation visibility
is scaled to about four real seconds at the current simulation speed.

Residents are nonblocking, untargetable and do not grant rewards or modify saves.
Their rendering and dialogue consume no gameplay RNG. The three existing town
sprite sets provide direction/appearance variation. Outdoor actors join the
normal depth-sorted draw list; indoor actors draw around the hero in foot order.
Mossgate now shares the wide inn renderer so its patrons are not hidden under
the old compact status panel. Its existing transaction/rest behavior is retained.

Run `tools/render_settlement_npcs.py` for native renderer captures in
`previews/npcs/screens.png`. `tests/test_settlement_npcs.cpp` covers room/chunk
visibility, walkable/reachable outdoor positions, dialogue, interaction priority,
chatter cooldown, rendering without RNG changes and dialogue at 20x speed.

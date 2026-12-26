# Hollow Road Cardputer

Cardputer-only firmware using the native 240 x 135 display. The device boots directly into Hollow Road with four persistent heroes in one shared world.

## Controls

| Key | Action |
| --- | --- |
| `;` / `.` or `W` / `S` | Move up/down |
| `,` / `/` or `A` / `D` | Move left/right |
| ENTER or E | Select the highlighted action or interact nearby |
| SPACE | Open/close the game menu |
| DEL | Go back |
| L or backtick | Toggle the text roster/event viewer |
| V | Toggle the lightweight text dashboard / graphics |
| I | Inventory and equipment |
| K | Skills and gear |
| M | Toggle manual control |
| G | Gather/chop nearby resource |
| F | Use the best carried healing item |
| H | Return to camp |
| 1-4 | Select hero |

Press **M** for persistent manual control. Movement keys also steer temporarily
in Auto; releasing them lets the hero decide again. Menus do not pause world
time or combat.

The menu's **Skill** row cycles all seven activities, including Woodcutting.
Selecting there or through **Skills and gear** holds that preference for **30
real minutes**, at every speed, even when 200 logs are already banked. Healing,
shelter and emergency combat remain available. Choosing another skill replaces
the preference; the hold expires while another hero is focused and clears on
death or restart.

The menu's **Speed** row cycles **1x, 10x and experimental 20x**. Restart returns
to 1x. Routine saves remain once per real minute, so 20x can lose about twenty
game minutes on power loss between checkpoints. Device performance at 20x still
needs hardware validation.

Press **V** for a text dashboard showing the focused hero, HP, gold, bag space,
training, area, current goal and recent events. It bypasses world graphics and
updates at most four times per real second during normal gameplay. **V** returns
to graphics. Existing inventory, bank, interaction and control screens remain
available in their normal form. Both views use the same simulation and saves;
inactive heroes stay frozen. Restart restores graphics. No USB mouse movement
is enabled by this experiment.

### Interactions and menus

- Approach a doorway, ladder, chest, workbench or tree and use **Enter/E**.
  Nearby prompts show the available action. Inside shops, the counter opens
  services; the doorway exits. Walking through the doorway also exits in Manual.
- Shop counters offer **Buy items**, **Sell surplus**, **Leave** and **Back**.
  The inn also offers **Rest / supper**, showing its price or free welcome.
  Buy lists show prices and support left/right paging; each purchase buys one
  item. Surplus sales retain the existing supply/equipment reserves.
- In the bank, select an item and press **Enter/E**, then choose **Deposit
  carried** or **Withdraw to bag**. Transfers move as many of that item as fit.
- **Del** goes back one screen or cancels an inn rest. Purchases charge only
  when selected; unfinished inn meals are not charged.
- Action menus hold the hero in place, not the world. Closing them restores
  the current Auto/Manual mode. Other gameplay shortcuts cannot act through an
  open menu. Retirement defaults to **Cancel** and needs an explicit selection.

## Storage

The microSD `/hollowroad/` directory holds chunk and death-loot state. NVS holds compact save metadata and versioned per-hero records.
The custom `partitions.csv` reserves 128 KB for NVS. Devices previously flashed
with `huge_app.csv` require the save migration described in
[PROJECT_CONTEXT.md](PROJECT_CONTEXT.md) before uploading this partition table.

## Build

Open `hollow-road.code-workspace`, or use `./launch-workspace.sh`.
The desktop shortcut **Hollow Road Workspace** opens this firmware project and
the adjacent game source together in that workspace.

```sh
pio run -e cardputer-hollowroad
pio run -e cardputer-hollowroad -t clean
pio run -e cardputer-hollowroad -t upload
```

The sole environment compiles the adjacent `~/Idle Atom/IdleAtom` source with pioarduino 55.03.37 and Arduino-ESP32 3.3.7. Download mode: switch off, hold G0, connect USB, release. Power-cycle after upload if the S3 remains in the ROM bootloader.

See [PROJECT_CONTEXT.md](PROJECT_CONTEXT.md) for architecture and verification notes.

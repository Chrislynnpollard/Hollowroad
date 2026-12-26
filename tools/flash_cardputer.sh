#!/usr/bin/env bash
# Always flash this wrapper, regardless of the editor's active folder.
set -euo pipefail
project_dir="$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
if command -v pio >/dev/null 2>&1; then
    pio_bin="$(command -v pio)"
elif [[ -x "$HOME/.platformio/penv/bin/pio" ]]; then
    pio_bin="$HOME/.platformio/penv/bin/pio"
else
    pio_bin="$HOME/.local/bin/pio"
fi
if [[ ! -x "$pio_bin" ]]; then
    echo "PlatformIO CLI not found. Install/enable the PlatformIO IDE extension." >&2
    exit 1
fi
# Firmware upload cannot write the removable SD card. Validate the paired pack first.
game_dir="$(CDPATH= cd -- "$project_dir/../../Idle Atom/IdleAtom" && pwd)"
python3 "$game_dir/tools/install_sd_art.py" check
printf 'SD artwork must also be installed: %s/sdcard/hollowroad/equipment.pak\n' "$game_dir"
restart_recorder=false
cleanup() {
    if "$restart_recorder"; then
        systemctl --user start cardputer-recorder.service || echo "Could not restart the recorder." >&2
    fi
}
trap cleanup EXIT
if systemctl --user is-active --quiet cardputer-recorder.service; then
    restart_recorder=true
    systemctl --user stop cardputer-recorder.service
fi
"$pio_bin" run --project-dir "$project_dir" -e cardputer-hollowroad -t upload
printf '\nUpload verified. If the screen stays blank, power-cycle without holding G0.\n'

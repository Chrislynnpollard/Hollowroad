#!/usr/bin/env bash
# Open the Hollow Road Cardputer workspace.
set -euo pipefail

workspace_dir="$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
workspace_file="$workspace_dir/hollow-road.code-workspace"

if [[ "${1:-}" == "--folder" ]]; then
  exec xdg-open "$workspace_dir"
fi

exec code --new-window "$workspace_file"

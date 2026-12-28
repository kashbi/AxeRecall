#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
ARTEFACTS="$ROOT_DIR/build/AxeRecall_artefacts/Release"

AU_SRC="$ARTEFACTS/AU/AxeRecall.component"
VST3_SRC="$ARTEFACTS/VST3/AxeRecall.vst3"

AU_DST="$HOME/Library/Audio/Plug-Ins/Components/AxeRecall.component"
VST3_DST="$HOME/Library/Audio/Plug-Ins/VST3/AxeRecall.vst3"

mkdir -p "$HOME/Library/Audio/Plug-Ins/Components" "$HOME/Library/Audio/Plug-Ins/VST3"

if [[ -d "$AU_SRC" ]]; then
    rm -rf "$AU_DST"
    cp -R "$AU_SRC" "$AU_DST"
    echo "Installed AU:   $AU_DST"
fi

if [[ -d "$VST3_SRC" ]]; then
    rm -rf "$VST3_DST"
    cp -R "$VST3_SRC" "$VST3_DST"
    echo "Installed VST3: $VST3_DST"
fi

echo "Validating Audio Unit with auval..."
auval -v aufx AxRl AxCs

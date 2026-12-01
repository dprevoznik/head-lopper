#!/bin/zsh
set -e
game_dir="${0:A:h}"
pyboy="$HOME/Library/Application Support/modretro-chromatic/toolchain/.local/pyboy-venv/bin/python"
exec "$pyboy" -m pyboy --window SDL2 --scale 4 --sound-volume 45 "$game_dir/build/Head-Lopper-Gatehouse.gbc"

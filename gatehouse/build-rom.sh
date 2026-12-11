#!/bin/sh
set -eu

game_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
sources="$game_dir/../plugins/gatehouse/engine/src"
mkdir -p "$game_dir/build"

"${GBDK_LCC:-lcc}" -DGATEHOUSE_STANDALONE -Wm-yC -Wm-yt0x1B -Wm-ya1 -Wm-yoA -autobank \
    -o "${1:-$game_dir/build/Head-Lopper-Gatehouse.gbc}" "$game_dir/src/gatehouse.c" \
    "$sources/gatehouse.c" "$sources/gatehouse_climb.c" "$sources/gatehouse_ui.c" "$sources/gatehouse_title.c" "$sources/room_art.c" "$sources/gatehouse_tiles.c" "$sources/rooms_0.c" "$sources/rooms_3.c"

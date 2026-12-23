#!/bin/bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 sanyokkua and contributors
# HPPoA's upgrade from 0.1.x (the bash installer), run by the shared install script after the app swap
# (installer/install_steps.sh migrate_old_layout; it ships as kit/games/hppoa/installer/migrate.sh):
#   bash migrate.sh <version of the app it replaced>     PORT_DATA, PORT_SAVES, PORT_APP, PORT_LOGS, PLAYER_ROOT set
# 0.1.x kept the game's own saves in the data folder (UDATA, TDATA), its build in the player folder's build/, and
# settings.ini with other keys. This version reads the saves from <saves>/xboxrecomp (the runtime's save folder).
# Every part looks at the files, not the version: what was moved is not there any more, so a run that did not finish is
# finished by the next one. Prints LOG lines; exit 1 when something could not be moved (the old files stay where they
# are and the next install tries again).
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
failed=0

# Moves $1 to $2, which is not there: copied beside it first, so $2 is whole or missing (the saves folder may be on
# another disk, where a move is a copy that can stop half way). The original goes last.
move_whole() {
  local part="${2%/*}/.moving-${2##*/}"
  rm -rf "$part" && cp -pRP "$1" "$part" && mv "$part" "$2" || { rm -rf "$part"; return 1; }
  rm -rf "$1" || echo "LOG Could not remove $1; it was copied to $2."
}

# Moves what is in $1 into $2, folder by folder; a file that $2 already has stays where it was (never overwritten).
merge_saves() {
  local child name list
  list="$(mktemp)" || { echo "LOG Could not list $1."; failed=1; return; }
  find "$1" -mindepth 1 -maxdepth 1 -print0 > "$list" || { echo "LOG Could not read $1; its saves stay there."; failed=1; }
  while IFS= read -r -d '' child; do
    name="${child##*/}"
    if [ ! -e "$2/$name" ] && [ ! -L "$2/$name" ]; then
      if move_whole "$child" "$2/$name"; then echo "LOG Moved the earlier version's saves $child to $2/$name."
      else echo "LOG Could not move $child to $2."; failed=1; fi
    elif [ -d "$child" ] && [ ! -L "$child" ] && [ -d "$2/$name" ] && [ ! -L "$2/$name" ]; then
      merge_saves "$child" "$2/$name"
    else
      echo "LOG Kept $child where it was: $2 already has $name."
    fi
  done < "$list"
  rm -f "$list"
  rmdir "$1" 2>/dev/null || true   # what stays in it (a save the new folder already has) keeps it
}

# The folder's real path (no links, no "." or ".."), or the path as given when it is no folder.
real() { (cd -P "$1" 2>/dev/null && pwd -P) || printf '%s\n' "$1"; }

# True when one of the paths after the first is the first or inside it. Upper and lower case count as the same, as on
# the Mac's own disks: on a disk where they differ, something may stay that could go.
inside() {
  local dir p
  dir="$(real "$1")"
  dir="${dir%/}"
  shift
  shopt -s nocasematch
  for p in "$@"; do
    [ -n "$p" ] || continue
    p="$(real "$p")"
    case "${p%/}/" in "$dir"/*) return 0 ;; esac
  done
  return 1
}

for name in UDATA TDATA; do
  src="$PORT_DATA/$name"; dst="$PORT_SAVES/xboxrecomp/$name"
  if [ -L "$src" ]; then
    echo "LOG $src is a link: its saves stay where they are. To use them, copy them to $dst."
    continue
  fi
  [ -d "$src" ] || continue
  mkdir -p "$dst" || { echo "LOG Could not make $dst; the saves stay in $src."; failed=1; continue; }
  merge_saves "$src" "$dst"
done
root="${PLAYER_ROOT:-}"
[ -n "$root" ] || { echo "LOG The player folder is unknown; the earlier settings were not looked at."; exit "$failed"; }
if [ -d "$root/player" ]; then
  /usr/bin/python3 -IB "$HERE/migrate_settings.py" "$root/player" || failed=1   # it logs why
fi
# Of the old build folder only what the 0.1.x installer made goes; anything else in it stays, and the folder with it.
build="$root/build"
if [ -d "$build" ] && [ ! -L "$build" ]; then
  for name in progress.txt game hppoa hppoa.icns; do
    path="$build/$name"
    [ -e "$path" ] || continue
    inside "$path" "$PORT_APP" "$PORT_DATA" "$PORT_SAVES" "${PORT_LOGS:-}" && continue   # a target the player chose
    rm -rf "$path" || { echo "LOG Could not remove the earlier installer's $path."; failed=1; }
  done
  rmdir "$build" 2>/dev/null || true
fi
exit "$failed"

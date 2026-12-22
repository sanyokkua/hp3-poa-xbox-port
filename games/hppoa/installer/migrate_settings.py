#!/usr/bin/python3 -IB
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 sanyokkua and contributors
"""Moves the settings of HPPoA 0.1.x (player/settings.ini, lower-case keys) to the settings menu's keys, once.

    /usr/bin/python3 -IB games/hppoa/installer/migrate_settings.py <player folder>/player
    /usr/bin/python3 -IB games/hppoa/installer/migrate_settings.py --snapshot <player folder>/player

migrate.sh runs it at the end of every install and rebuild; it prints LOG lines (the installer's protocol) and exits 1
when a file could not be read or written. It does nothing when there is no settings.ini or no 0.1.x key in it, or when
the file already has new keys. Otherwise it keeps the old file as settings-0.1.ini (an earlier different one is never
replaced: the next is settings-0.1-2.ini) and writes settings.ini with the new keys.

Only what the player changed from the 0.1.x default is carried over. What has no row in this version is named in the
log and left out, never guessed.

--snapshot (before_swap.sh, before the app swap) copies an old settings.ini to settings.ini.v01 unless a copy is there:
the new game may write settings.ini on quit before a failed move is retried. The retry reads the copy, keeps what the
new game wrote since, and deletes the copy once it has succeeded.
Python 3.9 standard library only.
"""
import os
import sys

TITLE = "Harry Potter Prisoner of Azkaban"
OLD_FILE = "settings.ini"
SNAPSHOT = "settings.ini.v01"
NEW_PREFIXES = ("HPPOA_", "RECOMP_", "key.")

# 0.1.2's defaults, the 14 keys in its table order
OLD_DEFAULTS = {"fullscreen": "1", "scale": "300", "picture": "fit", "fps": "title", "fxaa": "1", "aniso": "16",
                "effects": "bloom", "gamma": "original", "volume": "100", "vibration": "100", "keyboard": "1",
                "skip_logos": "0", "skip_cutscenes": "1", "fps_counter": "0"}


def same(*values):
    return {v: v for v in values}


SWITCH = same("0", "1")
TENS = [str(n) for n in range(0, 101, 10)]

# old key -> (new key, {old value: new value}). A value 0.1.x offered that is not in the map has no row here.
MAP = {
    "fullscreen": ("RECOMP_FULLSCREEN", SWITCH),
    "scale": ("HPPOA_SCALE", same("100", "200", "300", "400")),
    "picture": (None, {}),
    "fps": (None, {}),
    "fxaa": ("HPPOA_FXAA", SWITCH),
    "aniso": ("HPPOA_ANISO", same("1", "2", "4", "8", "16")),
    "effects": ("RECOMP_EFFECTS", same("off", "bloom")),
    "gamma": ("RECOMP_GAMMA", same("original", "modern", "warm")),
    "volume": ("RECOMP_VOLUME", same(*TENS)),
    "vibration": ("RECOMP_VIBRATION", {"0": "0"}),
    "keyboard": ("RECOMP_KEYBOARD", same("0", "1", "2")),
    "skip_logos": ("HPPOA_SKIP_LOGOS", SWITCH),
    "skip_cutscenes": ("HPPOA_SKIP_CUTSCENES", {"0": "0"}),
    "fps_counter": ("RECOMP_FPS_COUNTER", SWITCH),
}

WHY = {
    "scale": "this size is not offered; the game picks the best one for the display",
    "picture": "this version has no stretched picture; it shows 4:3",
    "fps": "there is no Frame Rate setting; the game runs at its own rate",
    "effects": "this version has no ambient occlusion; Effects is Off",
    "vibration": "there is only On and Off now; it is On",
    "skip_cutscenes": "it was on unless changed; it is Off now, turn it on under Tweaks",
}


def read_ini(text):
    """key=value lines; ';' and '#' start a comment line (the overlay's own reader)."""
    kv = {}
    for line in text.splitlines():
        line = line.strip()
        if not line or line[0] in ";#" or "=" not in line:
            continue
        key, value = line.split("=", 1)
        kv[key.strip()] = value.strip()
    return kv


def convert(old):
    """(new key/value pairs in MAP order, "key=value (reason)" for each one left out)."""
    new, dropped = [], []
    for key, (new_key, values) in MAP.items():
        if key not in old:
            continue
        value = old[key].lower()
        # skip_cutscenes is reported even at its default, 1: Start or Back skipped cutscenes and now does not
        if value == OLD_DEFAULTS[key] and key != "skip_cutscenes":
            continue
        if value in values:
            new.append((new_key, values[value]))
        else:
            dropped.append("%s=%s (%s)" % (key, old[key], WHY.get(key, "not a value this setting takes")))
    dropped += ["%s=%s (unknown setting)" % (k, v) for k, v in old.items() if k not in MAP]
    return new, dropped


def is_new_form(kv):
    return any(k.startswith(NEW_PREFIXES) for k in kv)


def is_old_form(kv):
    return not is_new_form(kv) and any(k in MAP for k in kv)


def read_bytes(path):
    with open(path, "rb") as f:
        return f.read()


def parse(data):
    return read_ini(data.decode("utf-8", "replace"))


def write_new(path, data):
    """`data` at `path`, whole or not at all, never over a file already there (OSError then)."""
    tmp = path + ".tmp"
    with open(tmp, "wb") as f:
        f.write(data)
    try:
        os.link(tmp, path)
    finally:
        os.unlink(tmp)


def keep_old(player, data):
    """The old file as settings-0.1.ini, or the next free settings-0.1-<n>.ini; its path."""
    n = 1
    while True:
        path = os.path.join(player, "settings-0.1.ini" if n == 1 else "settings-0.1-%d.ini" % n)
        if not os.path.lexists(path):
            write_new(path, data)
            return path
        if os.path.isfile(path) and read_bytes(path) == data:
            return path                                   # an earlier run that stopped before the new file
        n += 1


def snapshot(player):
    """Copies an old-form settings.ini; one from an earlier try is replaced (0.1.x may have been played since)."""
    path, copy = os.path.join(player, OLD_FILE), os.path.join(player, SNAPSHOT)
    if not os.path.isfile(path):
        return
    data = read_bytes(path)
    if is_old_form(parse(data)):
        tmp = copy + ".tmp"
        with open(tmp, "wb") as f:
            f.write(data)
        os.replace(tmp, copy)


def migrate(player):
    """Returns the LOG lines. Raises OSError when a file cannot be read or written."""
    path, copy = os.path.join(player, OLD_FILE), os.path.join(player, SNAPSHOT)
    source = copy if os.path.isfile(copy) else path
    if os.path.isfile(path) and is_old_form(parse(read_bytes(path))):
        source = path                                     # the new game never writes the old form: this is the newest
    if not os.path.isfile(source):
        return []
    data = read_bytes(source)
    old = parse(data)
    lines = []
    if is_old_form(old):
        new, dropped = convert(old)
        backup = keep_old(player, data)
        if source == copy and os.path.isfile(path):       # what the new game wrote since wins
            now = parse(read_bytes(path))
            if is_new_form(now):
                new = list({**dict(new), **now}.items())
        tmp = path + ".migrate.tmp"
        with open(tmp, "w", encoding="utf-8") as f:
            f.write("; %s\n" % TITLE)
            f.writelines("%s=%s\n" % pair for pair in new)
        os.replace(tmp, path)
        lines = ["LOG Settings of the earlier version moved to the new settings menu. The old file is %s." % backup]
        lines += ["LOG Setting not carried over: %s." % d for d in dropped]
    if os.path.lexists(copy):
        os.remove(copy)
    return lines


def main(argv):
    if len(argv) == 3 and argv[1] == "--snapshot":
        try:
            snapshot(argv[2])
        except OSError as e:
            print("LOG The earlier settings could not be copied before the update (%s)." % e.strerror)
            return 1
        return 0
    if len(argv) != 2:
        sys.exit(__doc__)
    try:
        for line in migrate(argv[1]):
            print(line)
    except OSError as e:
        print("LOG The settings of the earlier version could not be moved (%s); the next install tries again." %
              e.strerror)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))

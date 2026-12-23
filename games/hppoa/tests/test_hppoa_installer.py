# SPDX-License-Identifier: MIT
# Copyright (c) 2026 sanyokkua and contributors
"""Tests of HPPoA's installer fields and of its upgrade from 0.1.x (games/hppoa/installer/): settings.ini to the
settings menu's keys, the saves to the new save folder, the old build folder.

Run: /usr/bin/python3 -IB -m unittest discover -s games/hppoa/tests -p 'test_*.py'
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
MINE = os.path.join(REPO, "games", "hppoa", "installer")
sys.path.insert(0, MINE)
import migrate_settings as ms  # noqa: E402

STEPS = os.path.join(REPO, "installer", "install_steps.sh")
TITLE = "Harry Potter Prisoner of Azkaban"

# the file 0.1.2 writes when every setting is at its default (all 14 keys, in its table order)
DEFAULTS = ("; Harry Potter and the Prisoner of Azkaban: the settings menu's file\nfullscreen=1\nscale=300\npicture=fit\n"
            "fps=title\nfxaa=1\naniso=16\neffects=bloom\ngamma=original\nvolume=100\nvibration=100\nkeyboard=1\n"
            "skip_logos=0\nskip_cutscenes=1\nfps_counter=0\n")
# the file of a real 0.1.2 install with settings changed in the menu (the upgrade fixture)
FIXTURE = ("; x\nfullscreen=1\nscale=150\npicture=fit\nfps=60\nfxaa=1\naniso=16\neffects=ssao\ngamma=original\n"
           "volume=100\nvibration=50\nkeyboard=2\nskip_logos=0\nskip_cutscenes=0\nfps_counter=0\n")
EVERY = ("fullscreen=0\nscale=400\npicture=fill\nfps=60\nfxaa=0\naniso=1\neffects=off\ngamma=warm\nvolume=40\n"
         "vibration=0\nkeyboard=0\nskip_logos=1\nskip_cutscenes=1\nfps_counter=1\n")


def read(path):
    with open(path, "rb") as f:
        return f.read().decode("utf-8", "replace")


def write(path, text=""):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        f.write(text)


def tree(root):
    """{relative path: content} of every file under root."""
    return {os.path.relpath(os.path.join(d, n), root): read(os.path.join(d, n))
            for d, _, names in os.walk(root) for n in names}


def keys(dropped):
    return [line.split("=", 1)[0] for line in dropped]


class Convert(unittest.TestCase):
    def test_defaults_carry_nothing_and_only_skip_cutscenes_is_reported(self):
        new, dropped = ms.convert(ms.read_ini(DEFAULTS))
        self.assertEqual(new, [])
        self.assertEqual(keys(dropped), ["skip_cutscenes"])

    def test_every_changed_value_that_has_a_row(self):
        new, dropped = ms.convert(ms.read_ini(EVERY))
        self.assertEqual(new, [("RECOMP_FULLSCREEN", "0"), ("HPPOA_SCALE", "400"), ("HPPOA_FXAA", "0"),
                               ("HPPOA_ANISO", "1"), ("RECOMP_EFFECTS", "off"), ("RECOMP_GAMMA", "warm"),
                               ("RECOMP_VOLUME", "40"), ("RECOMP_VIBRATION", "0"), ("RECOMP_KEYBOARD", "0"),
                               ("HPPOA_SKIP_LOGOS", "1"), ("RECOMP_FPS_COUNTER", "1")])
        self.assertEqual(keys(dropped), ["picture", "fps", "skip_cutscenes"])

    def test_what_has_no_row_is_reported_and_never_guessed(self):
        new, dropped = ms.convert(ms.read_ini(FIXTURE))
        self.assertEqual(new, [("RECOMP_KEYBOARD", "2"), ("HPPOA_SKIP_CUTSCENES", "0")])   # turned off: stays off
        self.assertEqual(keys(dropped), ["scale", "fps", "effects", "vibration"])

    def test_unknown_keys_and_values_are_reported(self):
        new, dropped = ms.convert(ms.read_ini("zoom=3\nscale=abc\nvolume=44\nfxaa=\nkeyboard=7\ngamma=modern\n"))
        self.assertEqual(new, [("RECOMP_GAMMA", "modern")])
        self.assertEqual(sorted(keys(dropped)), ["fxaa", "keyboard", "scale", "volume", "zoom"])

    def test_case_does_not_matter_as_in_the_old_reader_defaults_stay_silent(self):
        self.assertEqual(ms.convert(ms.read_ini("picture=FIT\nfps=Title\ngamma=Original\n")), ([], []))

    def test_every_new_key_and_value_is_a_row_of_this_build(self):
        src = read(os.path.join(REPO, "games", "hppoa", "options.cpp")) + read(
            os.path.join(REPO, "games", "common", "engine_rows.inc"))
        for new_key, values in ms.MAP.values():
            if new_key is None:
                continue
            self.assertIn('"%s"' % new_key, src, new_key)
            for v in values.values():
                self.assertIn('"%s"' % v, src, "%s=%s" % (new_key, v))


class Migrate(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.d = tmp.name
        self.ini = os.path.join(self.d, "settings.ini")
        self.backup = os.path.join(self.d, "settings-0.1.ini")

    def test_the_old_file_is_kept_byte_for_byte_and_the_log_names_every_dropped_value(self):
        with open(self.ini, "wb") as f:
            f.write(FIXTURE.encode() + b"; \xff\r\n")
        lines = ms.migrate(self.d)
        with open(self.backup, "rb") as f:
            self.assertEqual(f.read(), FIXTURE.encode() + b"; \xff\r\n")
        self.assertEqual(read(self.ini), "; %s\nRECOMP_KEYBOARD=2\nHPPOA_SKIP_CUTSCENES=0\n" % TITLE)
        self.assertTrue(all(line.startswith("LOG ") for line in lines), lines)
        log = "\n".join(lines)
        for dropped in ("scale=150", "fps=60", "effects=ssao", "vibration=50"):
            self.assertIn(dropped, log)

    def test_a_second_run_does_nothing(self):
        write(self.ini, FIXTURE)
        ms.migrate(self.d)
        before = tree(self.d)
        self.assertEqual(ms.migrate(self.d), [])
        ms.snapshot(self.d)
        self.assertEqual(tree(self.d), before)

    def test_a_file_at_the_defaults_is_still_kept_as_the_old_file(self):
        """The new game rewrites settings.ini on quit without the old keys."""
        write(self.ini, DEFAULTS)
        ms.migrate(self.d)
        self.assertEqual(read(self.backup), DEFAULTS)
        self.assertEqual(read(self.ini), "; %s\n" % TITLE)

    def test_no_file_new_form_and_unrelated_files_are_left_alone(self):
        self.assertEqual(ms.migrate(self.d), [])
        for text in ("HPPOA_SCALE=200\n", "key.a=Space\n", "; only a comment\n"):
            write(self.ini, text)
            self.assertEqual(ms.migrate(self.d), [])
            self.assertEqual(tree(self.d), {"settings.ini": text})

    def test_an_earlier_backup_is_never_replaced(self):
        write(self.backup, "an earlier one")
        write(self.ini, FIXTURE)
        lines = ms.migrate(self.d)
        self.assertEqual(read(self.backup), "an earlier one")
        self.assertEqual(read(os.path.join(self.d, "settings-0.1-2.ini")), FIXTURE)
        self.assertIn("settings-0.1-2.ini", "\n".join(lines))

    def test_a_failed_write_changes_nothing_and_the_retry_finishes(self):
        write(self.ini, FIXTURE)
        os.mkdir(self.ini + ".migrate.tmp")
        with self.assertRaises(OSError):
            ms.migrate(self.d)
        self.assertEqual(read(self.ini), FIXTURE)
        os.rmdir(self.ini + ".migrate.tmp")
        ms.migrate(self.d)
        self.assertEqual(tree(self.d), {"settings-0.1.ini": FIXTURE, "settings.ini": "; %s\nRECOMP_KEYBOARD=2\nHPPOA_SKIP_CUTSCENES=0\n" % TITLE})

    def test_the_retry_reads_the_copy_and_keeps_what_the_new_game_wrote_since(self):
        write(self.ini, "gamma=warm\nvolume=40\n")
        ms.snapshot(self.d)
        write(self.ini, "; %s\nRECOMP_VOLUME=90\nkey.a=Space\n" % TITLE)    # the new game quit before the retry
        ms.migrate(self.d)
        self.assertEqual(read(self.ini), "; %s\nRECOMP_GAMMA=warm\nRECOMP_VOLUME=90\nkey.a=Space\n" % TITLE)
        self.assertEqual(read(self.backup), "gamma=warm\nvolume=40\n")
        self.assertFalse(os.path.exists(self.ini + ".v01"))

    def test_settings_changed_in_the_old_game_after_a_failed_swap_are_the_ones_carried(self):
        write(self.ini, "volume=40\n")
        ms.snapshot(self.d)
        write(self.ini, "volume=70\ngamma=warm\n")      # the swap failed: 0.1.x stayed and was played
        ms.migrate(self.d)                                # even without a new copy
        self.assertEqual(read(self.ini), "; %s\nRECOMP_GAMMA=warm\nRECOMP_VOLUME=70\n" % TITLE)
        self.assertEqual(read(self.backup), "volume=70\ngamma=warm\n")

    def test_the_copy_before_a_second_try_is_the_newer_file(self):
        write(self.ini, "volume=40\n")
        ms.snapshot(self.d)
        write(self.ini, "volume=70\n")
        ms.snapshot(self.d)
        self.assertEqual(read(self.ini + ".v01"), "volume=70\n")
        write(self.ini, "; %s\nRECOMP_VOLUME=90\n" % TITLE)   # the new game's file never replaces it
        ms.snapshot(self.d)
        self.assertEqual(read(self.ini + ".v01"), "volume=70\n")


class Upgrade(unittest.TestCase):
    """The shared install_steps.sh runs games/hppoa/installer/ as the kit ships it."""

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        t = os.path.realpath(tmp.name)
        kit = os.path.join(t, "kit")
        os.makedirs(os.path.join(kit, "games", "hppoa"))
        shutil.copy(os.path.join(REPO, "games", "hppoa", "game.json"), os.path.join(kit, "games", "hppoa"))
        shutil.copytree(MINE, os.path.join(kit, "games", "hppoa", "installer"))
        self.root = os.path.join(t, "home", "Library", "Application Support", TITLE)
        self.data = os.path.join(self.root, "game")
        self.saves = os.path.join(self.root, "saves")
        self.env = {"HOME": os.path.join(t, "home"), "PORT_KIT": kit, "PORT_GAME": "hppoa", "PORT_DATA": self.data,
                    "PORT_SAVES": self.saves, "PORT_WORK": os.path.join(self.data, "work"),
                    "PORT_LOGS": os.path.join(self.root, "logs"), "PORT_APP": os.path.join(t, "apps", TITLE + ".app"),
                    "PORT_MODE": "rebuild", "RECOMP_NO_DIALOG": "1"}
        os.makedirs(os.path.join(t, "apps"))
        self.udata = os.path.join(self.data, "UDATA", "4541004c")
        self.new = os.path.join(self.saves, "xboxrecomp", "UDATA", "4541004c")
        write(os.path.join(self.udata, "TitleMeta.xbx"), "meta")
        write(os.path.join(self.udata, "71370821DB7F", "SaveGame-0"), "slot")
        write(os.path.join(self.udata, "71370821DB7F", "SaveMeta.xbx"), "slot meta")
        os.makedirs(os.path.join(self.data, "TDATA", "4541004c"))
        write(os.path.join(self.root, "player", "settings.ini"), FIXTURE)
        write(os.path.join(self.root, "build", "progress.txt"), "100")

    def finish(self):
        write(os.path.join(self.env["PORT_WORK"], "app.new", "new.txt"), "n")
        r = subprocess.run(["/bin/bash", "-c", 'source "$1"; step_finish', "_", STEPS],
                           env=dict(os.environ, **self.env), capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        return r.stdout

    def pending(self):
        return os.path.exists(os.path.join(self.root, "migrate.pending"))

    def test_saves_settings_and_build_folder_then_a_second_run_changes_nothing(self):
        saves = tree(self.udata)
        out = self.finish()
        self.assertEqual(tree(self.new), saves)
        self.assertTrue(os.path.isdir(os.path.join(self.saves, "xboxrecomp", "TDATA", "4541004c")))
        for gone in ("game/UDATA", "game/TDATA", "build"):
            self.assertFalse(os.path.exists(os.path.join(self.root, gone)), gone)
        self.assertIn("fps=60", out)
        self.assertFalse(self.pending())
        before = tree(self.root)
        out = self.finish()
        self.assertEqual(tree(self.root), before)
        self.assertNotIn("Settings", out)
        self.assertNotIn("Moved", out)

    def test_a_forced_failure_stays_pending_and_the_retry_finishes(self):
        saves = tree(self.udata)
        write(os.path.join(self.saves, "xboxrecomp"), "a file where the save folder goes")
        blocker = os.path.join(self.root, "player", "settings.ini.migrate.tmp")
        os.makedirs(blocker)
        self.finish()
        self.assertTrue(self.pending())
        self.assertEqual(tree(self.udata), saves)
        os.remove(os.path.join(self.saves, "xboxrecomp"))
        os.rmdir(blocker)
        self.finish()
        self.assertFalse(self.pending())
        self.assertEqual(tree(self.new), saves)
        self.assertEqual(read(os.path.join(self.root, "player", "settings-0.1.ini")), FIXTURE)

    def test_a_save_the_new_folder_already_has_is_kept_in_both_places(self):
        write(os.path.join(self.new, "TitleMeta.xbx"), "newer")
        out = self.finish()
        self.assertEqual(read(os.path.join(self.new, "TitleMeta.xbx")), "newer")
        self.assertEqual(read(os.path.join(self.udata, "TitleMeta.xbx")), "meta")
        self.assertEqual(read(os.path.join(self.new, "71370821DB7F", "SaveGame-0")), "slot")
        self.assertIn("Kept", out)

    def test_a_linked_save_folder_is_left_and_named(self):
        real = os.path.join(self.root, "elsewhere")
        os.rename(os.path.join(self.root, "game", "UDATA"), real)
        os.symlink(real, os.path.join(self.root, "game", "UDATA"))
        saves = tree(real)
        out = self.finish()
        self.assertEqual(tree(real), saves)
        self.assertIn("is a link", out)

    def test_a_save_cut_short_on_the_way_is_never_taken_for_the_save(self):
        saves = tree(self.udata)
        fake = os.path.join(self.root, "bin")             # the move to another disk stops half way: a full disk
        for tool in ("cp", "mv"):
            write(os.path.join(fake, tool), '#!/bin/bash\nfor to; do :; done\nfrom="${@: -2:1}"\n'
                  'case "$from" in "%s"/*) mkdir -p "$to/71370821DB7F"; printf s > "$to/71370821DB7F/SaveGame-0"; exit 1 ;; esac\n'
                  'exec /bin/%s "$@"\n' % (self.data, tool))
            os.chmod(os.path.join(fake, tool), 0o755)
        run = ["/bin/bash", os.path.join(MINE, "migrate.sh"), "0.1.2"]
        env = dict(os.environ, PLAYER_ROOT=self.root, **self.env)
        r = subprocess.run(run, env=dict(env, PATH=fake + ":/usr/bin:/bin"), capture_output=True, text=True)
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertEqual(tree(self.udata), saves)         # the old saves are whole
        self.assertFalse(os.path.exists(self.new))        # and the game sees none of the cut one
        r = subprocess.run(run, env=env, capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual(tree(os.path.join(self.saves, "xboxrecomp", "UDATA")),
                         {os.path.join("4541004c", k): v for k, v in saves.items()})

    def test_the_game_folder_in_the_old_build_folder_stays_whatever_its_case(self):
        # the disk's names have no case, and a path may be spelled in more than one way: all the same folder, build/game
        for way in (("Game",), (".", "game"), ("..", "build", "game")):
            data = os.path.join(self.root, "build", *way)
            with self.subTest(way=way):
                self.keeps_game_folder(data)

    def keeps_game_folder(self, data):
        write(os.path.join(data, "default.xbe"), "x")
        r = subprocess.run(["/bin/bash", os.path.join(MINE, "migrate.sh"), "0.1.2"], capture_output=True, text=True,
                           env=dict(os.environ, **dict(self.env, PLAYER_ROOT=self.root, PORT_DATA=data)))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual(read(os.path.join(data, "default.xbe")), "x")

    def test_only_the_old_installers_own_things_leave_the_build_folder(self):
        build = os.path.join(self.root, "build")
        write(os.path.join(build, "game", "gen", "a.c"))
        write(os.path.join(build, "hppoa"))
        write(os.path.join(build, "hppoa.icns"))
        write(os.path.join(build, "my notes.txt"), "mine")
        self.finish()
        self.assertEqual(tree(build), {"my notes.txt": "mine"})
        self.assertFalse(self.pending())


class Fields(unittest.TestCase):
    def test_installer_json_names_this_game_as_its_game_json_does(self):
        with open(os.path.join(REPO, "installer", "installer.json")) as f:
            c = json.load(f)
        with open(os.path.join(REPO, "games", "hppoa", "game.json")) as f:
            game = json.load(f)
        self.assertEqual((c["title"], c["prefix"], c["platform"]), (TITLE, "HPPOA", "Xbox"))
        self.assertEqual(c["bundle_id"], "io.github.sanyokkua.hppoa.installer")
        self.assertEqual(c["source"], "https://github.com/sanyokkua/hp3-poa-xbox-port")
        [g] = c["games"]
        for key in ("id", "title", "prefix", "bundle_id", "space_needed_mb"):
            self.assertEqual(g[key], game[key], key)
        self.assertEqual(g["legacy_install"], {"marker": "~/Library/Application Support/{title}/game/default.xbe",
                                               "keep": ["UDATA", "TDATA"]})
        self.assertIsNone(re.search("Sorcerer|HP1", json.dumps(c)))


if __name__ == "__main__":
    unittest.main()

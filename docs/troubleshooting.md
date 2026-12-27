# Troubleshooting

## Installing

| Problem | What to do |
|---|---|
| macOS says the installer cannot be opened | Allow it once: see [macOS blocks the installer](#macos-blocks-the-installer) |
| macOS says the file is damaged | Delete it and download it again from [Releases](https://github.com/sanyokkua/hp3-poa-xbox-port/releases/latest) |
| Command Line Tools are missing | Open Terminal, type `xcode-select --install`, wait until it finishes, press **Try again** in the installer |
| The installer refuses your disc image | It says why. It must be a supported version, as `.iso`, `.xiso`, `.bin`, `.cue`, or a folder with the unpacked files: see "Supported discs" in the [game notes](games/hppoa.md#supported-discs) |
| Not enough disk space | You need about 2.3 GB. Free some space, then try again |
| The installer says the game is running | Quit **Harry Potter Prisoner of Azkaban** first, then try again |
| The installation stops with an error | Try once more. If it stops again, click **Show log** there and report it (below) |

### macOS blocks the installer

The installer is not checked by Apple, so macOS blocks it the first time. Do this only with a file from this project's
[Releases](https://github.com/sanyokkua/hp3-poa-xbox-port/releases/latest) page. The picture is an example: your installer has another name.

1. Open the installer once and close the message with **Done**.
2. Open **System Settings > Privacy & Security** and scroll down to **Security**. Click **Open Anyway** next to the installer's name.

   <img src="screenshots/macos/1-privacy-and-security.webp" width="480" alt="The Security section of Privacy & Security, with Open Anyway next to the blocked installer">

3. macOS asks once more. Click **Open Anyway**.

   <img src="screenshots/macos/2-open-anyway.webp" width="260" alt="macOS asks whether to open the installer, with the buttons Open Anyway and Done">

4. Confirm with Touch ID or your Mac password. The installer opens, and macOS does not ask for this copy again.

   <img src="screenshots/macos/3-touch-id-or-password.webp" width="260" alt="macOS asks for Touch ID or an administrator's password">

You do not need to change **Allow applications from**.

## Playing

| Problem | What to do |
|---|---|
| The game runs slowly | Lower **Resolution Scale** in the settings menu |
| The controller does nothing | Check it in the settings menu: **Controls > Test controller and keys** |
| The settings menu does not open with F1 | On a MacBook press **fn+F1**, or use **Cmd+,** |
| A setting made things worse | **Other > All settings > Reset to default** |

## Known issues

| What you see | When | What to do |
|---|---|---|
| The game closed by itself as a story scene started | Seen once. The likely cause is fixed in 0.2.2 | Start again and load your save. Please send the log, most of all if it has a line that starts with `[sound]` |
| The game does not feel smooth | It runs at 30 frames a second, as on the Xbox | Try a **Frame Rate** of 60 in Tweaks (not fully tested) |
| Frames drop with **Frame Rate** 60 | High Resolution Scale | Choose 3x or lower |
| A head turns, or something at the sides appears late | **Aspect Ratio** is 16:9 or Screen | Choose 4:3 |
| A scene plays although **Skip Cutscenes** is on | Each scene needs a press of Start or Back | Wait a moment, then press it |
| Loading screens do not move smoothly | About 20 frames a second; the one before the first level 12 to 25 for about 6 seconds | Nothing to do |
| The picture stops for a moment | A level loads, or an effect is drawn for the first time | Wait. The game goes on |
| The button pictures show Xbox buttons | With any controller | Use the table in the [Player guide](player-guide.md#controls) |
| The game goes on behind the settings menu | In a cutscene, a loading screen or the game's menus | Nothing to do: the port pauses the game only while you walk around |

**Not tested:** The later chapters and the end of the game; the Carpe Retractum pull and lip movement at 60 fps; the owl and Peeves at the sides
of a wide picture; the delay between the controller and the screen; what LB and RB do; other Macs than an M1 Pro.

## Logs and reports

1. Write down what you did, what you expected and what happened.
2. Open the logs: settings menu, **Other > Logs**. If the game does not start, open the `logs` folder in Finder
   ([where it is](player-guide.md#files-and-folders)). The game's last log is `hppoa.log`; the names with `.1` to `.5` at the end are the ones before it. The installer's logs are
   files named `install-` with the date and time; its error screen opens them with **Show log**.
3. Open an [issue](https://github.com/sanyokkua/hp3-poa-xbox-port/issues) with the game, the port's version, your Mac, the macOS version, a
   screenshot and the log.

Read the log before you attach it: it can contain folder names of your Mac. Never attach game files.

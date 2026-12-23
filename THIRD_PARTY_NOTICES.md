# Third-party notices

Harry Potter Prisoner of Azkaban for Mac (GPL-3.0-or-later, `LICENSE`) is built on the work below. The installer ships each one's
license text in `Contents/Resources/kit/licenses/`.

| Project | What it gives | Where | License |
|---|---|---|---|
| [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) by sp00nz | the Xbox lifter (Python) and runtime: kernel, NV2A, audio, input, USB | `engine/xboxrecomp`, the kit's `lift/` and libraries | MIT |
| [nfsu1-sw](https://github.com/antoxa2584x/nfsu1-sw) by antoxa2584x | how the game is recompiled, and the lifter and runtime fixes that remain | `engine/xboxrecomp` | no license file upstream; used here under this project's GPL-3.0-or-later, with credit (see `NOTICE`) |
| [nfsu2-ios](https://github.com/myUdav4iik/nfsu2-ios) by myUdav4iik | generic engine changes, as far as they remain. In 0.1.x also the Apple host and Metal renderer | `engine/xboxrecomp` | no license file upstream; as above |
| [nfsu2-sw](https://github.com/antoxa2584x/nfsu2-sw) by antoxa2584x | the engine around xboxrecomp in 0.1.x, replaced in 0.2.0 | git history | no license file upstream; as above |
| [HP-POA-Xbox-Recomp](https://github.com/MiddleDucky/HP-POA-Xbox-Recomp) by MiddleDucky | facts about this game (hidden functions, the 60 fps clock and cutscenes, the movie player, the second skin pass) | `games/hppoa/` | MIT |
| [HP3-Recompiled](https://github.com/Barthes-Recompiled/HP3-Recompiled) by Barthes-Recompiled and MiddleDucky | facts about this game (bring-up notes, region data, hidden functions, the clock) | `games/hppoa/` | MIT |
| [HP-COS-Xbox-Recomp](https://github.com/MiddleDucky/HP-COS-Xbox-Recomp) by MiddleDucky | runtime code and facts that came with the Chamber of Secrets tree in 0.1.x; what may remain | `engine/xboxrecomp` | MIT |
| [HP2-Recompiled](https://github.com/Barthes-Recompiled/HP2-Recompiled) by Barthes-Recompiled (a fork of HP-COS) | the fast-forward design of 0.1.x | git history | MIT |
| [HP-PS-Xbox-Recomp](https://github.com/MiddleDucky/HP-PS-Xbox-Recomp) by MiddleDucky | the controller design and code of 0.1.x | git history | MIT |
| [NFSU2Deadware](https://github.com/LeoDeadware/NFSU2Deadware) by LeoDeadware | the Mac engine patches, kit builder, disc import and icon of 0.1.x | git history | MIT |
| [nfsu1-android](https://github.com/cherepavel/nfsu1-android) by cherepavel | ideas behind some runtime fixes (our code is written from descriptions) | `engine/xboxrecomp/src/kernel` | GPL-3.0-or-later |
| [xemu](https://github.com/xemu-project/xemu) | the APU (MCPX audio) and its type shim inside xboxrecomp | the kit's libraries (relinked on the player's Mac) | LGPL-2.1-or-later |
| [reUndr-ps5](https://github.com/bystritskiy/reUndr-ps5) by bystritskiy | the idea of the disc check by section digests | `mac/xbe_check.py` (written for these ports) | MIT |
| [Dear ImGui](https://github.com/ocornut/imgui) 1.92.9 by Omar Cornut | the settings menu's drawing, Metal backend | `overlay/third_party/imgui` | MIT |
| [Roboto](https://fonts.google.com/specimen/Roboto) Medium | the settings menu's font, compiled in | `overlay/fonts` | Apache-2.0 |
| [SpeedBreaker](https://github.com/SpeedBreakerProject) by project(u) | the settings menu's design | `overlay/` (written for these ports) | GPL-3.0-or-later |
| [Capstone](https://github.com/capstone-engine/capstone) | the x86 disassembler the lifter uses | the kit's `py/capstone` | BSD-3-Clause |
| [SDL3](https://github.com/libsdl-org/SDL) 3.4.16 | window, input, gamepads, sound | `libSDL3.dylib` | Zlib |
| [sdl2-compat](https://github.com/libsdl-org/sdl2-compat) 2.32.74 | SDL2's API on SDL3 (the runtime is written against SDL2) | `libSDL2-2.0.0.dylib` | Zlib |

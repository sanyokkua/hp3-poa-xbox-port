# SPDX-License-Identifier: MIT
# Harry Potter and the Prisoner of Azkaban (Xbox, USA): what engine/CMakeLists.txt builds for -DGAME=hppoa.
# The XDK hooks, the step lock (steplock.c, addresses in clock.c), the wide picture (view.c), the research switches
# (devtools.c), Tweaks (tweaks.c), the sound guard (sound_guard.c) and the music library's gate (music_gate.c).
set(GAME_TARGET hppoa_recomp)
set(GAME_PREFIX HPPOA)
set(GAME_HOOKS_SRC ${GAME_DIR}/hooks.c)
set(GAME_SOURCES
    ${GAME_HOOKS_SRC}
    ${GAME_DIR}/game.c
    ${GAME_DIR}/clock.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/steplock.c
    ${GAME_DIR}/view.c
    ${GAME_DIR}/devtools.c
    ${GAME_DIR}/tweaks.c
    ${GAME_DIR}/sound_guard.c
    ${GAME_DIR}/music_gate.c
    ${GAME_DIR}/apt_text.c
    ${GAME_DIR}/pause.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/boot.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/diag.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/xdk/xdk_hooks.c
)
set(GAME_OPTIONS_SRC ${GAME_DIR}/options.cpp)
# The highest Resolution Scale step whose GPU time (p99 12.1 ms of 16.7; 4x 17.8) has room for Tweaks > 60 fps, measured on
# the train on an M1 Pro: the first-run step is the display's best one, never above this. 0 = no cap.
set(GAME_SCALE_SMOOTH_MAX 3)
set(GAME_PAD_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src/common/xbox_pad.cpp)

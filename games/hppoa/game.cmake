# SPDX-License-Identifier: MIT
# Harry Potter and the Prisoner of Azkaban (Xbox, USA): what engine/CMakeLists.txt builds for -DGAME=hppoa.
# The XDK hooks, the step lock (steplock.c, addresses in clock.c), the wide picture (view.c), the research switches
# (devtools.c) and Tweaks (tweaks.c).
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
    ${GAME_DIR}/apt_text.c
    ${GAME_DIR}/pause.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/boot.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/diag.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/xdk/xdk_hooks.c
)
set(GAME_OPTIONS_SRC ${GAME_DIR}/options.cpp)
set(GAME_PAD_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src/common/xbox_pad.cpp)

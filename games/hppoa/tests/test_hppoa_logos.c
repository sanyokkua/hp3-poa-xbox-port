/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * Skip Logo Movies' choice (hppoa_logic.h): the movie-start routine 0x1AC0A0 gets the Apt name before the colon. */
#include <stdio.h>
#include "hppoa_logic.h"

static int fails;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

int main(void)
{
    /* the EA logo (EAC_<region>) and the Warner Bros. logo */
    CHECK(hppoa_logo_movie("EAC_USA"));
    CHECK(hppoa_logo_movie("EAC_UK"));
    CHECK(hppoa_logo_movie("eac_usa"));
    CHECK(hppoa_logo_movie("wb"));
    CHECK(hppoa_logo_movie("WB"));
    /* the intro and the front end's movies play */
    CHECK(!hppoa_logo_movie("Intro"));
    CHECK(!hppoa_logo_movie("attract"));
    CHECK(!hppoa_logo_movie("FILMUS"));
    CHECK(!hppoa_logo_movie("gallery"));
    CHECK(!hppoa_logo_movie("wb2"));
    CHECK(!hppoa_logo_movie("w"));
    CHECK(!hppoa_logo_movie("EAC"));
    CHECK(!hppoa_logo_movie(""));
    CHECK(!hppoa_logo_movie(NULL));
    if (fails)
        return 1;
    printf("hppoa logos ok\n");
    return 0;
}

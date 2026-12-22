/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * The dev tools' parsers (hppoa_logic.h): HPPOA_START_CHAPTER, HPPOA_SETPOS, HPPOA_POKE8, HPPOA_CALL. */
#include <stdio.h>
#include <string.h>
#include "hppoa_logic.h"

static int fails;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

int main(void)
{
    int ch = 99, room = 99;
    uint32_t ms = 0;
    float p[3] = {0, 0, 0};
    HppoaPoke pk[4];
    HppoaCall calls[3];

    /* HPPOA_START_CHAPTER=<chapter>[:<room>]: room -1 (no override) when left out */
    CHECK(hppoa_parse_start("3", &ch, &room) && ch == 3 && room == -1);
    CHECK(hppoa_parse_start("0:42", &ch, &room) && ch == 0 && room == 42);
    CHECK(hppoa_parse_start("1:-1", &ch, &room) && ch == 1 && room == -1);
    CHECK(!hppoa_parse_start("", &ch, &room));
    CHECK(!hppoa_parse_start(NULL, &ch, &room));
    CHECK(!hppoa_parse_start("x", &ch, &room));
    CHECK(!hppoa_parse_start("2:", &ch, &room));
    CHECK(!hppoa_parse_start("2:3x", &ch, &room));
    CHECK(!hppoa_parse_start("-1", &ch, &room));    /* -1 is "no chapter" in the game */

    /* HPPOA_SETPOS=<game ms>,x,y,z */
    CHECK(hppoa_parse_setpos("206000,1881.5,451,-1650", &ms, p) && ms == 206000u && p[0] == 1881.5f && p[1] == 451.0f &&
          p[2] == -1650.0f);
    CHECK(!hppoa_parse_setpos("206000,1,2", &ms, p));
    CHECK(!hppoa_parse_setpos("a,1,2,3", &ms, p));
    CHECK(!hppoa_parse_setpos("5,1,2,3,4", &ms, p));
    CHECK(!hppoa_parse_setpos(NULL, &ms, p));

    /* HPPOA_POKE8=<hex va>=<byte>,... (byte decimal or 0x hex) */
    CHECK(hppoa_parse_pokes("36A93C=1,0x36AC30=0x01", pk, 4) == 2 && pk[0].va == 0x36A93Cu && pk[0].v == 1 &&
          pk[1].va == 0x36AC30u && pk[1].v == 1);
    CHECK(hppoa_parse_pokes("36A93C=255", pk, 4) == 1 && pk[0].v == 255);
    CHECK(hppoa_parse_pokes("36A93C=256", pk, 4) == 0);          /* not a byte */
    CHECK(hppoa_parse_pokes("36A93C", pk, 4) == 0);
    CHECK(hppoa_parse_pokes("1=1,2=2,3=3,4=4,5=5", pk, 4) == 4);  /* at most max */
    CHECK(hppoa_parse_pokes("zz=1", pk, 4) == 0);
    CHECK(hppoa_parse_pokes(NULL, pk, 4) == 0);
    CHECK(hppoa_menu_press("2500:start:200,5000:a:200", 2499) == 0);
    CHECK(hppoa_menu_press("2500:start:200,5000:a:200", 2500) == 's');
    CHECK(hppoa_menu_press("2500:start:200,5000:a:200", 2700) == 0);
    CHECK(hppoa_menu_press("2500:start:200,5000:a:200", 5199) == 'a');
    CHECK(hppoa_menu_press("2500:start", 2500) == 0 && hppoa_menu_press("", 0) == 0);

    /* HPPOA_CALL=<game ms>:<name>[,...] */
    CHECK(hppoa_parse_calls("70000:Cutscene_DinerCarMalfoyAttacks", calls, 3) == 1 && calls[0].ms == 70000u &&
          !strcmp(calls[0].name, "Cutscene_DinerCarMalfoyAttacks"));
    CHECK(hppoa_parse_calls("1:a,2:CutScene_DinerCarDoTauntRon", calls, 3) == 2 && calls[1].ms == 2u &&
          !strcmp(calls[1].name, "CutScene_DinerCarDoTauntRon"));
    CHECK(hppoa_parse_calls("1:a b", calls, 3) == 0);             /* names: letters, digits, _ */
    CHECK(hppoa_parse_calls("1:", calls, 3) == 0);
    CHECK(hppoa_parse_calls(":x", calls, 3) == 0);
    CHECK(hppoa_parse_calls("1:x,bad,2:y", calls, 3) == 2 && !strcmp(calls[1].name, "y"));   /* bad entries skipped */
    {
        char longname[100];
        memset(longname, 'a', sizeof longname);
        memcpy(longname, "1:", 2);
        longname[99] = 0;
        CHECK(hppoa_parse_calls(longname, calls, 3) == 0);         /* too long for the guest buffer */
    }

    if (fails)
        return 1;
    printf("hppoa devtools ok\n");
    return 0;
}

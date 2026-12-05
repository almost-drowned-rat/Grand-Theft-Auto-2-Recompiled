/* GTA 2 Recompiled - MULTIPLAYER (M9.3, 2026-12-05): the lobby in the main menu, the start of a network game. */
#ifndef GTA2_MP_H
#define GTA2_MP_H

#include <stddef.h>
#include <stdint.h>
#include "wr.h"

/* menu lines (ids); headings have MPL_HEAD set */
enum {
    MPL_HEAD = 0x1000,
    MPL_NAME = 1, MPL_HOST, MPL_CODE, MPL_LAN_HEAD, MPL_SEARCHING,
    MPL_INVITE, MPL_HOSTNAME, MPL_MAP, MPL_TYPE, MPL_LIMIT, MPL_TIME, MPL_SPEED, MPL_COPS,
    MPL_PLAYERS_HEAD, MPL_START, MPL_LEAVE, MPL_MSG,
    MPL_LAN0 = 0x100,      /* + entry */
    MPL_PLAYER0 = 0x200,   /* + peer id */
};
enum { MPP_MAIN, MPP_LOBBY };

void gta2_mp_init(void);                      /* main.c, before the game runs */
int  gta2_mp_boot(void);                      /* 1 = this start is a network game (a fresh session file) */
int  gta2_mp_was_network(void);
void gta2_mp_netui(X86Ctx *ctx, uint32_t ui); /* sub_004089C0's replacement: eax = 1 OK, 0 cancel */

/* the menu (gta2_menu.c) */
void gta2_mp_open(void);                      /* the MULTIPLAYER page is entered */
int  gta2_mp_auto_pending(void);              /* tests: GTA2_MP_AUTO - open the page by itself (once) */
void gta2_mp_auto_run(void);
void gta2_mp_tick(void);                      /* every frame while a MULTIPLAYER page shows */
int  gta2_mp_page(void);                      /* MPP_MAIN / MPP_LOBBY: where the menu should be */
int  gta2_mp_lines(int page, int *ids, int max);
const char *gta2_mp_line_label(int id);
void gta2_mp_line_value(int id, char *v, size_t cap);
int  gta2_mp_line_change(int id, int d);      /* 1 = changed */
int  gta2_mp_line_enter(int id);             /* 1 = done something (sound select), 0 = refused */
void gta2_mp_back(void);                      /* B / Esc: leave the lobby */
int  gta2_mp_editing(void);                   /* a name / code is being typed */
void gta2_mp_edit_step(const uint8_t *dik, int left, int right, int up, int down, int enter, int esc);

#endif

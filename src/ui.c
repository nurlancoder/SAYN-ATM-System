/*
 * ui.c — Screen rendering (banner, menu, header, footer, boot animation).
 * Kept separate from business logic so the "view" layer can be restyled
 * without touching a single line of banking logic.
 */

#ifndef _WIN32
    #define _POSIX_C_SOURCE 200809L
#endif

#include "atm.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#if ATM_PLATFORM_WINDOWS
    #include <windows.h>
    #define ATM_SLEEP_MS(ms) Sleep(ms)
#else
    static void atm_sleep_ms(long ms) {
        struct timespec ts;
        ts.tv_sec = ms / 1000;
        ts.tv_nsec = (ms % 1000) * 1000000L;
        nanosleep(&ts, NULL);
    }
    #define ATM_SLEEP_MS(ms) atm_sleep_ms(ms)
#endif

#define BOX_WIDTH 48

void ui_hr(char ch) {
    printf("+");
    for (int i = 0; i < BOX_WIDTH; i++) putchar(ch == '+' ? '=' : ch);
    printf("+\n");
}

void ui_box_title(AtmColor color, const char *title) {
    color_set(color);
    ui_hr('=');
    int pad_left  = (BOX_WIDTH - (int)strlen(title)) / 2;
    int pad_right = BOX_WIDTH - (int)strlen(title) - pad_left;
    if (pad_left < 0) pad_left = 0;
    if (pad_right < 0) pad_right = 0;
    printf("|%*s%s%*s|\n", pad_left, "", title, pad_right, "");
    ui_hr('=');
    color_reset();
}

void ui_line(const char *text) {
    printf("| %-*s |\n", BOX_WIDTH - 2, text);
}

void ui_display_boot_animation(void) {
    clear_screen();
    color_set(C_TITLE);
    printf("\n");
    printf("        +==================================+\n");
    printf("        |   SAYN BANK SISTEMI YUKLENIR...   |\n");
    printf("        +==================================+\n\n");
    color_reset();

    printf("        Yuklenir: [");
    fflush(stdout);
    for (int i = 0; i < 24; i++) {
        color_set(C_SUCCESS);
        printf("#");
        color_reset();
        fflush(stdout);
        ATM_SLEEP_MS(50);
    }
    printf("] 100%%\n\n");

    color_set(C_SUCCESS);
    printf("        * Sistem hazirdir!\n");
    printf("        # Tehlukesizlik protokollari aktivdir\n");
    printf("        # Sifreli səsləşmə yükləndi\n");
    printf("        $ ATM xidmete hazirdir\n\n");
    color_reset();
    
    ATM_SLEEP_MS(500);
    
    color_set(C_INFO);
    printf("        [!] Zehmet olmasa PIN kodunuzu tehlukesiz saxlayin\n");
    color_reset();
    printf("\n");

    pause_system();
}

void ui_display_header(const AtmState *state) {
    clear_screen();
    color_set(C_TITLE);
    printf("\n");
    printf("  #####  ##### ##  ## ###   #\n");
    printf("  ##     ##  ## ##  ## ###  #\n");
    printf("  #####  ###### ## ##  #### #\n");
    printf("      ## ##  ##  ###   # ####\n");
    printf("  #####  ##  ##   #    #   ##\n");
    printf("\n");
    ui_hr('=');
    ui_line("     SAYN BANKI - ATM SISTEMI v3.0");
    ui_line("   Gelecein Elektron Bankcilik Sistemi");
    ui_hr('=');
    color_reset();

    color_set(C_MUTED);
    ui_line(" * Powered by M.Nurlan");
    ui_line(" @ nurlanmammadli2@gmail.com");
    ui_hr('=');
    color_reset();
    (void)state;
}

void ui_display_menu(const AtmState *state) {
    time_t now = time(NULL);
    struct tm ltm;
#if ATM_PLATFORM_WINDOWS
    localtime_s(&ltm, &now);
#else
    localtime_r(&now, &ltm);
#endif

    printf("\n");
    color_set(C_ACCENT);
    ui_hr('-');
    ui_line("            ESAS MENYU");
    ui_hr('-');
    color_reset();

    ui_line(" 1 -> Naqdlasdirma (Pul Cixarma)");
    ui_line(" 2 -> Hesaba Meblag Elave Etmek");
    ui_line(" 3 -> Cari Balansi Gostermek");
    ui_line(" 4 -> Emeliyyat Tarixcesi");
    ui_line(" 5 -> PIN Kodu Deyisdirmek");
    ui_line(" 6 -> Sistemden Cixis");

    color_set(C_ACCENT);
    ui_hr('-');
    color_reset();

    char line[64];
    snprintf(line, sizeof(line), " Balans: %.2f AZN | Tarix: %02d.%02d.%04d",
             state->balance, ltm.tm_mday, ltm.tm_mon + 1, ltm.tm_year + 1900);
    ui_line(line);
    
    char time_line[64];
    snprintf(time_line, sizeof(time_line), " Saat: %02d:%02d:%02d",
             ltm.tm_hour, ltm.tm_min, ltm.tm_sec);
    ui_line(time_line);

    color_set(C_ACCENT);
    ui_hr('-');
    color_reset();
    
    /* Show session timeout warning if less than 1 minute remaining */
    if (state->session_start > 0) {
        double elapsed = difftime(now, state->session_start);
        double remaining = ATM_SESSION_TIMEOUT - elapsed;
        if (remaining > 0 && remaining < 60) {
            color_set(C_WARN);
            char warn_line[64];
            snprintf(warn_line, sizeof(warn_line), "! Sesiya %.0f saniyeye sona catir", remaining);
            ui_line(warn_line);
            color_reset();
        }
    }
}

void ui_display_footer(void) {
    printf("\n");
    color_set(C_MUTED);
    ui_hr('=');
    ui_line("           DEVELOPER MELUMATI");
    ui_hr('=');
    ui_line(" Developer : M.Nurlan");
    ui_line(" LinkedIn  : /in/nurlan-memmedli-b6a55b308");
    ui_line(" Email     : nurlanmammadli2@gmail.com");
    ui_line(" Location  : Sumqayit, Azerbaijan");
    ui_hr('=');
    ui_line(" (c) 2025 SAYN Banking System v3.0");
    ui_line(" License: MIT | All rights reserved");
    ui_hr('=');
    color_reset();
}

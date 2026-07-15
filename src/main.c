/*
 * ============================================================================
 *  SAYN ATM System v3.0 — Advanced Electronic Banking System
 * ============================================================================
 *  Developer : M.Nurlan
 *  LinkedIn  : https://www.linkedin.com/in/nurlan-m%C9%99mm%C9%99dli-b6a55b308/
 *  Email     : nurlanmammadli2@gmail.com
 *  License   : MIT
 *
 *  Changelog v2.0 -> v3.0
 *  ------------------------------------------------------------------------
 *   [FIX]  Real cross-platform colour output (ANSI + Windows VT100),
 *          previously colour only worked on Windows.
 *   [FIX]  strcpy() -> snprintf() everywhere a fixed buffer is written to
 *          (removed a real buffer-overflow risk).
 *   [FIX]  Deposits had no upper bound; added ATM_MAX_DEPOSIT.
 *   [FIX]  scanf() failures on EOF (Ctrl+D / piped input) could hang the
 *          program in an infinite loop; every read now fails safely.
 *   [FIX]  Removed unused variables / dead code flagged by -Wall -Wextra.
 *   [FIX]  New PIN can no longer silently equal the old PIN.
 *   [IMPROVEMENT] Split a single 615-line file into logical modules
 *          (auth / transactions / ui / utils / color / state).
 *   [IMPROVEMENT] All mutable data now lives in one AtmState struct
 *          instead of loose global variables.
 *   [IMPROVEMENT] Added a Makefile with -Wall -Wextra -Werror -std=c11
 *          (project now builds with zero warnings).
 * ============================================================================
 */

#include "atm.h"
#include <stdio.h>

static void print_boxed_message(AtmColor color, const char *title,
                                  const char *lines[], int line_count) {
    color_set(color);
    ui_hr('=');
    ui_line(title);
    ui_hr('=');
    for (int i = 0; i < line_count; i++) {
        ui_line(lines[i]);
    }
    ui_hr('=');
    color_reset();
}

int main(void) {
    color_init();

    AtmState state;
    state_init(&state);

    ui_display_boot_animation();

    if (!auth_login(&state)) {
        const char *lines[] = {
            " Maksimum cehd sayina catdiniz!",
            " Kartiniz tehlukesizlik sebebi ile bloklandi",
            " Zehmet olmasa bankla elaqe saxlayin"
        };
        print_boxed_message(C_ERROR, "  SISTEME DAXIL OLMA UGURSUZLUGU",
                             lines, 3);
        pause_system();
        return 1;
    }

    state.session_active = true;
    {
        const char *lines[] = {
            " Tebrikler! Giris ugurlu oldu",
            " SAYN Bank sistemine xos gelmisiniz",
            " Butun emeliyyatlar heyata kecirile biler"
        };
        print_boxed_message(C_SUCCESS, "   SISTEME UGURLA DAXIL OLDUNUZ",
                             lines, 3);
    }
    pause_system();

    int choice = 0;
    do {
        /* Check for session timeout before displaying menu */
        if (is_session_timeout(&state)) {
            color_set(C_ERROR);
            printf("\nX Sesiya vaxti bitdi! Tehlukesizlik ucun avtomatik cixis edilir.\n");
            color_reset();
            state.session_active = false;
            pause_system();
            break;
        }
        
        ui_display_header(&state);
        ui_display_menu(&state);

        if (!read_int("\n-> Seciminizi daxil edin (1-6): ", &choice)) {
            /* EOF reached — exit the loop cleanly instead of spinning. */
            color_set(C_ERROR);
            printf("\nX Giris axini sona catdi. Sesiya sonlandirilir.\n");
            color_reset();
            break;
        }

        switch (choice) {
            case MENU_WITHDRAWAL: txn_withdraw(&state);      break;
            case MENU_DEPOSIT:    txn_deposit(&state);       break;
            case MENU_BALANCE:    txn_show_balance(&state);  break;
            case MENU_HISTORY:    txn_show_history(&state);  break;
            case MENU_PIN_CHANGE: txn_change_pin(&state);    break;
            case MENU_EXIT:       txn_logout(&state);        break;
            default: {
                const char *lines[] = { " Zehmet olmasa 1-6 arasi reqem secin" };
                print_boxed_message(C_ERROR, "         YANLIS SECIM!", lines, 1);
                pause_system();
                break;
            }
        }
    } while (choice != MENU_EXIT && state.session_active);

    return 0;
}

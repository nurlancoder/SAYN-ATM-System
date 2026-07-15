/*
 * auth.c — PIN-based authentication with a bounded attempt counter.
 */

#include "atm.h"
#include <stdio.h>

bool auth_login(AtmState *state) {
    int attempts = 0;

    while (attempts < ATM_MAX_PIN_ATTEMPTS) {
        clear_screen();
        color_set(C_WARN);
        ui_hr('=');
        ui_line("       TEHLUKESIZLIK YOXLAMASI");
        ui_hr('=');
        color_reset();

        char remaining_line[64];
        snprintf(remaining_line, sizeof(remaining_line),
                  " Qalan cehd: %d", ATM_MAX_PIN_ATTEMPTS - attempts);
        ui_line(" PIN kodunuzu daxil edin");
        ui_line(remaining_line);
        color_set(C_WARN);
        ui_hr('=');
        color_reset();

        int pin = 0;
        if (!read_pin("\n-> PIN: ", &pin)) {
            /* EOF (e.g. Ctrl+D / piped input ended) — treat as failed
             * attempt instead of looping forever, then stop asking. */
            color_set(C_ERROR);
            printf("\nX Giris deyeri oxuna bilmedi. Sesiya sonlandirilir.\n");
            color_reset();
            return false;
        }

        if (validate_pin(pin) && pin == state->pin) {
            color_set(C_SUCCESS);
            printf("\n* Autentifikasiya ugurlu!\n");
            color_reset();
            txn_record(state, TXN_LOGIN, 0, "Sisteme ugurlu giris");
            
            /* Initialize session timeout on successful login */
            reset_session_timeout(state);
            
            return true;
        }

        attempts++;
        color_set(C_ERROR);
        ui_hr('=');
        ui_line("           YANLIS PIN KOD!");
        ui_hr('=');
        if (attempts < ATM_MAX_PIN_ATTEMPTS) {
            char left_line[64];
            snprintf(left_line, sizeof(left_line),
                      " Qalan cehd sayi: %d", ATM_MAX_PIN_ATTEMPTS - attempts);
            ui_line(left_line);
            ui_line(" Yeniden cehd edin");
        } else {
            ui_line(" Maksimum cehd sayi asildi!");
            ui_line(" Kartiniz bloklanacaq");
        }
        ui_hr('=');
        color_reset();
        pause_system();
    }

    return false;
}

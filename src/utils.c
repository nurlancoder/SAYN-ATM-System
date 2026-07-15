/*
 * utils.c — Small, safe, cross-platform helper functions.
 *
 * All user input in v2.0 went through raw scanf() calls whose failure
 * paths were inconsistent: some cleared the input buffer, some looped
 * forever on EOF (e.g. piped input / Ctrl+D), and none of them protected
 * against locale/format edge cases. read_int() / read_amount() below
 * centralise that logic in one place and always return a clean bool
 * success flag instead.
 */

#ifndef _WIN32
    #define _POSIX_C_SOURCE 200809L
    #define _DEFAULT_SOURCE
#endif

#include "atm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if ATM_PLATFORM_WINDOWS
    #include <windows.h>
    #define ATM_CLEAR_CMD "cls"
#else
    #include <unistd.h>
    #include <termios.h>
    #define ATM_CLEAR_CMD "clear"
#endif

void clear_screen(void) {
    /* NOLINT: system() call limited to a fixed, non-user-controlled string.
     * The return value is intentionally ignored — if clearing the screen
     * fails there's nothing meaningful we can do about it, but we still
     * capture it (and cast to void) to keep -Wunused-result silent
     * instead of masking genuinely unchecked calls elsewhere. */
    int rc = system(ATM_CLEAR_CMD);
    (void)rc;
}

void pause_system(void) {
    color_set(C_MUTED);
    printf("\n  Davam etmek ucun Enter duymesine basin...");
    color_reset();
    fflush(stdout);

    int c;
    while ((c = getchar()) != '\n' && c != EOF) { /* discard */ }
}

void clear_input_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { /* discard */ }
}

void get_timestamp(char *out, size_t out_size) {
    time_t now = time(NULL);
    struct tm ltm;

#if ATM_PLATFORM_WINDOWS
    localtime_s(&ltm, &now);
#else
    localtime_r(&now, &ltm);
#endif

    snprintf(out, out_size, "%02d.%02d.%04d %02d:%02d",
              ltm.tm_mday, ltm.tm_mon + 1, ltm.tm_year + 1900,
              ltm.tm_hour, ltm.tm_min);
}

bool validate_pin(int pin) {
    /* Basic format validation only - weak PIN checking is separate */
    return pin >= ATM_PIN_MIN && pin <= ATM_PIN_MAX;
}

/* Strong PIN validation for new PIN selection */
bool validate_pin_strength(int pin) {
    /* Check for common weak PINs */
    const int weak_pins[] = {1234, 1111, 0000, 1212, 7777, 4321};
    const int weak_count = sizeof(weak_pins) / sizeof(weak_pins[0]);
    
    if (!validate_pin(pin)) {
        return false;
    }
    
    /* Check for sequential or repeated digits */
    int digits[4];
    digits[0] = pin / 1000;
    digits[1] = (pin / 100) % 10;
    digits[2] = (pin / 10) % 10;
    digits[3] = pin % 10;
    
    /* Check if all digits are the same */
    if (digits[0] == digits[1] && digits[1] == digits[2] && digits[2] == digits[3]) {
        return false;
    }
    
    /* Check for sequential digits (ascending or descending) */
    bool ascending = (digits[0] + 1 == digits[1] && digits[1] + 1 == digits[2] && digits[2] + 1 == digits[3]);
    bool descending = (digits[0] - 1 == digits[1] && digits[1] - 1 == digits[2] && digits[2] - 1 == digits[3]);
    if (ascending || descending) {
        return false;
    }
    
    /* Check against common weak PINs */
    for (int i = 0; i < weak_count; i++) {
        if (pin == weak_pins[i]) {
            return false;
        }
    }
    
    return true;
}

/* Reads a single integer safely. Returns false on EOF or unrecoverable
 * input error so callers can abort gracefully instead of looping forever. */
bool read_int(const char *prompt, int *out) {
    if (prompt) {
        printf("%s", prompt);
        fflush(stdout);
    }

    if (scanf("%d", out) != 1) {
        if (feof(stdin)) {
            return false;
        }
        clear_input_buffer();
        return false;
    }
    clear_input_buffer();
    return true;
}

/* Reads a positive monetary amount. Rejects negative numbers and NaN/inf
 * producing input; keeps re-prompting on malformed (non-numeric) input,
 * but returns false immediately on EOF so the caller can't hang forever. */
bool read_amount(const char *prompt, double *out) {
    printf("%s", prompt);
    fflush(stdout);

    while (1) {
        int result = scanf("%lf", out);

        if (result == 1) {
            clear_input_buffer();
            if (*out < 0 || *out != *out /* NaN guard */) {
                color_set(C_ERROR);
                printf("  X Meblag menfi ola bilmez!\n");
                color_reset();
                printf("%s", prompt);
                fflush(stdout);
                continue;
            }
            /* Check for infinity */
            if (*out > 1e15 || *out < -1e15) {
                color_set(C_ERROR);
                printf("  X Meblag heddi asir!\n");
                color_reset();
                printf("%s", prompt);
                fflush(stdout);
                continue;
            }
            return true;
        }

        if (feof(stdin)) {
            return false;
        }

        color_set(C_ERROR);
        printf("  X Yanlis format! Reqem daxil edin: ");
        color_reset();
        fflush(stdout);
        clear_input_buffer();
    }
}

/* Reads PIN with masking (shows asterisks instead of actual digits) */
bool read_pin(const char *prompt, int *out) {
    printf("%s", prompt);
    fflush(stdout);

    char pin_str[16];
    int i = 0;
    int c;
    
    /* Disable echo for PIN input */
#if ATM_PLATFORM_WINDOWS
    HANDLE hStdin = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(hStdin, &mode);
    SetConsoleMode(hStdin, mode & ~(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT));
#else
    struct termios orig_term, new_term;
    tcgetattr(STDIN_FILENO, &orig_term);
    new_term = orig_term;
    new_term.c_lflag &= ~(ECHO | ICANON);
    new_term.c_cc[VMIN] = 1;
    new_term.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &new_term);
#endif
    
    while ((c = getchar()) != '\n' && c != EOF && i < 15) {
        if (c >= '0' && c <= '9') {
            pin_str[i++] = (char)c;
            printf("*");
            fflush(stdout);
        } else if (c == '\b' || c == 127) { /* Backspace */
            if (i > 0) {
                i--;
                printf("\b \b");
                fflush(stdout);
            }
        }
    }
    pin_str[i] = '\0';
    printf("\n");
    
#if ATM_PLATFORM_WINDOWS
    /* Restore console mode */
    SetConsoleMode(hStdin, mode);
#else
    /* Restore terminal settings */
    tcsetattr(STDIN_FILENO, TCSANOW, &orig_term);
#endif
    
    if (i == 0) {
        return false;
    }
    
    *out = atoi(pin_str);
    return validate_pin(*out);
}

/* Check if session has timed out */
bool is_session_timeout(const AtmState *state) {
    if (!state->session_active || state->session_start == 0) {
        return false;
    }
    
    time_t now = time(NULL);
    double elapsed = difftime(now, state->session_start);
    return elapsed >= ATM_SESSION_TIMEOUT;
}

/* Reset session timeout timer */
void reset_session_timeout(AtmState *state) {
    state->session_start = time(NULL);
}

/* Validate amount is within reasonable bounds */
bool is_valid_amount(double amount) {
    if (amount < 0 || amount != amount) { /* Negative or NaN */
        return false;
    }
    if (amount > 1e15) { /* Infinity guard */
        return false;
    }
    return true;
}

/* Check if balance is within system limits */
bool is_balance_within_limits(double balance) {
    return balance >= 0 && balance <= ATM_MAX_BALANCE;
}

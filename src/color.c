/*
 * color.c — True cross-platform colour + UTF-8 support.
 *
 * The original v2.0 code called `system("color XX")`, which is a
 * Windows-only command; on Linux/macOS it silently did nothing, so the
 * "colourful terminal interface" feature advertised in the README never
 * actually worked outside Windows. This version uses real ANSI escape
 * sequences everywhere, and on Windows explicitly turns on
 * ENABLE_VIRTUAL_TERMINAL_PROCESSING (supported on Windows 10+) so the
 * exact same codes render correctly there too — one code path, every OS.
 */

#include "atm.h"
#include <stdio.h>

#if ATM_PLATFORM_WINDOWS
    #include <windows.h>
#endif

void color_init(void) {
#if ATM_PLATFORM_WINDOWS
    /* Make Windows console understand UTF-8 text (ə, ö, ü, ş, ç, ğ, İ ...) */
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    /* Enable ANSI escape sequence processing on modern Windows consoles */
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(hOut, &mode)) {
            SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }
#endif
}

void color_set(AtmColor color) {
    switch (color) {
        case C_INFO:    printf("\033[36m");        break; /* cyan    */
        case C_SUCCESS: printf("\033[1;32m");       break; /* bold green */
        case C_WARN:    printf("\033[1;33m");       break; /* bold yellow */
        case C_ERROR:   printf("\033[1;31m");       break; /* bold red */
        case C_ACCENT:  printf("\033[1;35m");       break; /* bold magenta */
        case C_MUTED:   printf("\033[90m");         break; /* gray */
        case C_TITLE:   printf("\033[1;34m");       break; /* bold blue */
        case C_RESET:
        default:        printf("\033[0m");          break;
    }
}

void color_reset(void) {
    printf("\033[0m");
}

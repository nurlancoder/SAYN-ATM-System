/*
 * ============================================================================
 *  SAYN ATM System v3.0 — Advanced Electronic Banking System
 * ============================================================================
 *  Developer : M.Nurlan
 *  LinkedIn  : https://www.linkedin.com/in/nurlan-m%C9%99mm%C9%99dli-b6a55b308/
 *  Email     : nurlanmammadli2@gmail.com
 *  License   : MIT
 * ============================================================================
 *  atm.h — Public API: constants, types and function prototypes shared
 *  across every translation unit of the project.
 * ============================================================================
 */

#ifndef SAYN_ATM_H
#define SAYN_ATM_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

/* ------------------------------------------------------------------------ *
 *  Platform detection                                                      *
 * ------------------------------------------------------------------------ */
#ifdef _WIN32
    #define ATM_PLATFORM_WINDOWS 1
#else
    #define ATM_PLATFORM_WINDOWS 0
#endif

/* ------------------------------------------------------------------------ *
 *  Business rule constants                                                 *
 * ------------------------------------------------------------------------ */
#define ATM_MAX_PIN_ATTEMPTS     3
#define ATM_MIN_WITHDRAWAL       10.0
#define ATM_MAX_WITHDRAWAL       2000.0
#define ATM_MAX_DEPOSIT          50000.0
#define ATM_DAILY_LIMIT          5000.0
#define ATM_MAX_TRANSACTIONS     100
#define ATM_PIN_MIN              1000
#define ATM_PIN_MAX              9999
#define ATM_DESC_LEN             64
#define ATM_TIMESTAMP_LEN        20
#define ATM_STARTING_BALANCE     750.63
#define ATM_DEFAULT_PIN          1234
#define ATM_MAX_BALANCE          999999999.99
#define ATM_SESSION_TIMEOUT      300  /* 5 minutes in seconds */
#define ATM_MIN_SESSION_TIMEOUT  60   /* 1 minute minimum */

/* ------------------------------------------------------------------------ *
 *  Types                                                                   *
 * ------------------------------------------------------------------------ */
typedef enum {
    TXN_WITHDRAWAL = 1,
    TXN_DEPOSIT,
    TXN_BALANCE_CHECK,
    TXN_HISTORY_VIEW,
    TXN_PIN_CHANGE,
    TXN_LOGIN,
    TXN_LOGOUT
} TransactionType;

typedef enum {
    MENU_WITHDRAWAL = 1,
    MENU_DEPOSIT    = 2,
    MENU_BALANCE    = 3,
    MENU_HISTORY    = 4,
    MENU_PIN_CHANGE = 5,
    MENU_EXIT       = 6
} MenuChoice;

typedef struct {
    int    id;
    TransactionType type;
    double amount;
    double balance_after;
    char   timestamp[ATM_TIMESTAMP_LEN];
    char   description[ATM_DESC_LEN];
} Transaction;

/* Single source of truth for mutable application state (no bare globals
 * scattered across files — everything lives behind this struct). */
typedef struct {
    double      balance;
    int         pin;
    double      daily_withdrawn;
    Transaction transactions[ATM_MAX_TRANSACTIONS];
    int         transaction_count;
    bool        session_active;
    time_t      session_start;
    int         transaction_id_counter;
} AtmState;

/* ------------------------------------------------------------------------ *
 *  color.c — cross-platform ANSI colour handling                          *
 * ------------------------------------------------------------------------ */
typedef enum {
    C_RESET = 0,
    C_INFO,     /* cyan   */
    C_SUCCESS,  /* green  */
    C_WARN,     /* yellow */
    C_ERROR,    /* red    */
    C_ACCENT,   /* magenta*/
    C_MUTED,    /* white/gray */
    C_TITLE     /* bold blue */
} AtmColor;

void color_init(void);                 /* enables ANSI/VT100 + UTF-8 codepage */
void color_set(AtmColor color);
void color_reset(void);

/* ------------------------------------------------------------------------ *
 *  utils.c — small cross-platform helpers                                  *
 * ------------------------------------------------------------------------ */
void   clear_screen(void);
void   pause_system(void);
void   clear_input_buffer(void);
void   get_timestamp(char *out, size_t out_size);
bool   validate_pin(int pin);
bool   validate_pin_strength(int pin);
bool   read_int(const char *prompt, int *out);
bool   read_amount(const char *prompt, double *out);
bool   read_pin(const char *prompt, int *out);
bool   is_session_timeout(const AtmState *state);
void   reset_session_timeout(AtmState *state);
bool   is_valid_amount(double amount);
bool   is_balance_within_limits(double balance);

/* ------------------------------------------------------------------------ *
 *  ui.c — screens / rendering                                              *
 * ------------------------------------------------------------------------ */
void ui_display_boot_animation(void);
void ui_display_header(const AtmState *state);
void ui_display_menu(const AtmState *state);
void ui_display_footer(void);
void ui_box_title(AtmColor color, const char *title);
void ui_line(const char *text);
void ui_hr(char ch);

/* ------------------------------------------------------------------------ *
 *  auth.c — authentication                                                 *
 * ------------------------------------------------------------------------ */
bool auth_login(AtmState *state);

/* ------------------------------------------------------------------------ *
 *  transactions.c — core banking operations                                */
void txn_record(AtmState *state, TransactionType type, double amount,
                 const char *description);
void txn_withdraw(AtmState *state);
void txn_deposit(AtmState *state);
void txn_show_balance(AtmState *state);
void txn_show_history(const AtmState *state);
void txn_change_pin(AtmState *state);
void txn_logout(AtmState *state);

/* ------------------------------------------------------------------------ *
 *  state.c — application state lifecycle                                   */
void state_init(AtmState *state);

#endif /* SAYN_ATM_H */

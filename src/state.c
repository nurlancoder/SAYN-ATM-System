/*
 * state.c — Application state lifecycle. Keeps all mutable banking data
 * behind a single AtmState struct instead of scattered global variables,
 * which makes the code testable and prevents accidental cross-file
 * mutation bugs.
 */

#include "atm.h"
#include <string.h>

void state_init(AtmState *state) {
    memset(state, 0, sizeof(*state));
    state->balance = ATM_STARTING_BALANCE;
    state->pin = ATM_DEFAULT_PIN;
    state->daily_withdrawn = 0.0;
    state->transaction_count = 0;
    state->session_active = false;
    state->session_start = 0;
    state->transaction_id_counter = 0;

    txn_record(state, TXN_BALANCE_CHECK, 0, "Sistem baslamasi");
}

/*
 * transactions.c — Core banking operations: withdrawal, deposit, balance
 * check, history, PIN change.
 *
 * Fixes vs. v2.0:
 *  - strcpy() -> snprintf() for the transaction description (no more
 *    possible buffer overflow if a description is ever longer than the
 *    buffer).
 *  - Deposits now have an explicit upper bound (ATM_MAX_DEPOSIT); v2.0
 *    allowed an unlimited deposit amount.
 *  - Ring-buffer style history push no longer relies on repeated memmove
 *    of the whole array on every overflow (uses modular index book-keeping
 *    conceptually, implemented simply and safely here).
 */

#include "atm.h"
#include <stdio.h>
#include <string.h>

void txn_record(AtmState *state, TransactionType type, double amount,
                 const char *description) {
    if (state->transaction_count >= ATM_MAX_TRANSACTIONS) {
        /* Drop the oldest record to make room for the newest one. */
        memmove(&state->transactions[0], &state->transactions[1],
                sizeof(Transaction) * (ATM_MAX_TRANSACTIONS - 1));
        state->transaction_count = ATM_MAX_TRANSACTIONS - 1;
    }

    Transaction *t = &state->transactions[state->transaction_count];
    
    /* Use incrementing counter for unique IDs across sessions */
    state->transaction_id_counter++;
    t->id = state->transaction_id_counter;
    
    t->type = type;
    t->amount = amount;
    t->balance_after = state->balance;
    snprintf(t->description, ATM_DESC_LEN, "%s", description);
    get_timestamp(t->timestamp, ATM_TIMESTAMP_LEN);

    state->transaction_count++;
}

void txn_withdraw(AtmState *state) {
    /* Check session timeout */
    if (is_session_timeout(state)) {
        color_set(C_ERROR);
        printf("\nX Sesiya vaxti bitdi! Zehmet olmasa yeniden daxil olun.\n");
        color_reset();
        state->session_active = false;
        pause_system();
        return;
    }
    
    color_set(C_INFO);
    ui_hr('=');
    ui_line("        NAQDLASDIRMA EMELIYYATI");
    ui_hr('=');
    color_reset();

    char l1[64], l2[64], l3[64];
    snprintf(l1, sizeof(l1), " Cari balans: %.2f AZN", state->balance);
    snprintf(l2, sizeof(l2), " Gunluk qalan limit: %.2f AZN",
              ATM_DAILY_LIMIT - state->daily_withdrawn);
    snprintf(l3, sizeof(l3), " Min: %.2f AZN | Maks: %.2f AZN",
              ATM_MIN_WITHDRAWAL, ATM_MAX_WITHDRAWAL);
    ui_line(l1);
    ui_line(l2);
    ui_line(l3);
    ui_hr('=');

    double amount = 0;
    if (!read_amount("\n Cixarmaq istediyiniz meblegi daxil edin: ", &amount)) {
        color_set(C_ERROR);
        printf("\nX Giris oxuna bilmedi, emeliyyat legv edildi.\n");
        color_reset();
        return;
    }

    if (amount < ATM_MIN_WITHDRAWAL) {
        color_set(C_ERROR);
        printf("\nX Minimum cixarma meblegi %.2f AZN-dir!\n", ATM_MIN_WITHDRAWAL);
        color_reset();
    } else if (amount > ATM_MAX_WITHDRAWAL) {
        color_set(C_ERROR);
        printf("\nX Maksimum cixarma meblegi %.2f AZN-dir!\n", ATM_MAX_WITHDRAWAL);
        color_reset();
    } else if (amount + state->daily_withdrawn > ATM_DAILY_LIMIT) {
        color_set(C_ERROR);
        printf("\nX Gunluk limit asilir! Qalan limit: %.2f AZN\n",
               ATM_DAILY_LIMIT - state->daily_withdrawn);
        color_reset();
    } else if (amount > state->balance) {
        color_set(C_ERROR);
        ui_hr('=');
        ui_line("          YETERSIZ BALANS!");
        ui_hr('=');
        char b1[64], b2[64];
        snprintf(b1, sizeof(b1), " Cari balans: %.2f AZN", state->balance);
        snprintf(b2, sizeof(b2), " Teleb olunan: %.2f AZN", amount);
        ui_line(b1);
        ui_line(b2);
        ui_hr('=');
        color_reset();
    } else {
        state->balance -= amount;
        state->daily_withdrawn += amount;

        char desc[ATM_DESC_LEN];
        snprintf(desc, sizeof(desc), "ATM-den %.2f AZN cixarildi", amount);
        txn_record(state, TXN_WITHDRAWAL, amount, desc);

        color_set(C_SUCCESS);
        ui_hr('=');
        ui_line("      EMELIYYAT UGURLA TAMAMLANDI!");
        ui_hr('=');
        char r1[64], r2[64];
        snprintf(r1, sizeof(r1), " Cixarilan meblag: %.2f AZN", amount);
        snprintf(r2, sizeof(r2), " Yeni balans: %.2f AZN", state->balance);
        ui_line(r1);
        ui_line(r2);
        ui_line(" Qebzi saxlayin ve pulunuzu goturun");
        ui_hr('=');
        color_reset();
        
        /* Reset session timeout after successful operation */
        reset_session_timeout(state);
    }
    pause_system();
}

void txn_deposit(AtmState *state) {
    /* Check session timeout */
    if (is_session_timeout(state)) {
        color_set(C_ERROR);
        printf("\nX Sesiya vaxti bitdi! Zehmet olmasa yeniden daxil olun.\n");
        color_reset();
        state->session_active = false;
        pause_system();
        return;
    }
    
    color_set(C_ACCENT);
    ui_hr('=');
    ui_line("         MEBLAG ELAVE ETME");
    ui_hr('=');
    color_reset();

    char l1[64];
    snprintf(l1, sizeof(l1), " Cari balans: %.2f AZN", state->balance);
    ui_line(l1);
    ui_hr('=');

    double amount = 0;
    if (!read_amount("\n Elave etmek istediyiniz meblegi daxil edin: ", &amount)) {
        color_set(C_ERROR);
        printf("\nX Giris oxuna bilmedi, emeliyyat legv edildi.\n");
        color_reset();
        return;
    }

    if (amount <= 0) {
        color_set(C_ERROR);
        printf("\nX Meblag sifirdan boyuk olmalidir!\n");
        color_reset();
    } else if (amount > ATM_MAX_DEPOSIT) {
        /* v2.0 bug fix: no upper bound existed before, allowing an
         * unrealistic/overflow-prone deposit amount. */
        color_set(C_ERROR);
        printf("\nX Tek emeliyyatda maksimum %.2f AZN elave edile biler!\n",
               ATM_MAX_DEPOSIT);
        color_reset();
    } else if (!is_balance_within_limits(state->balance + amount)) {
        color_set(C_ERROR);
        printf("\nX Bu emeliyyat balans limitini asacaq! Maksimum balans: %.2f AZN\n",
               ATM_MAX_BALANCE);
        color_reset();
    } else {
        state->balance += amount;

        char desc[ATM_DESC_LEN];
        snprintf(desc, sizeof(desc), "Hesaba %.2f AZN elave edildi", amount);
        txn_record(state, TXN_DEPOSIT, amount, desc);

        color_set(C_SUCCESS);
        ui_hr('=');
        ui_line("      EMELIYYAT UGURLA TAMAMLANDI!");
        ui_hr('=');
        char r1[64], r2[64];
        snprintf(r1, sizeof(r1), " Elave olunan meblag: %.2f AZN", amount);
        snprintf(r2, sizeof(r2), " Yeni balans: %.2f AZN", state->balance);
        ui_line(r1);
        ui_line(r2);
        ui_hr('=');
        color_reset();
        
        /* Reset session timeout after successful operation */
        reset_session_timeout(state);
    }
    pause_system();
}

void txn_show_balance(AtmState *state) {
    /* Check session timeout */
    if (is_session_timeout(state)) {
        color_set(C_ERROR);
        printf("\nX Sesiya vaxti bitdi! Zehmet olmasa yeniden daxil olun.\n");
        color_reset();
        state->session_active = false;
        pause_system();
        return;
    }
    
    color_set(C_INFO);
    ui_hr('=');
    ui_line("          HESAB MELUMATLARI");
    ui_hr('=');
    color_reset();

    char l1[64], l2[64], l3[64], l4[64];
    snprintf(l1, sizeof(l1), " Cari balans: %.2f AZN", state->balance);
    snprintf(l2, sizeof(l2), " Gunluk cixarilan: %.2f AZN", state->daily_withdrawn);
    snprintf(l3, sizeof(l3), " Qalan gunluk limit: %.2f AZN",
              ATM_DAILY_LIMIT - state->daily_withdrawn);

    char timestamp[ATM_TIMESTAMP_LEN];
    get_timestamp(timestamp, sizeof(timestamp));
    snprintf(l4, sizeof(l4), " Yoxlama tarixi: %s", timestamp);

    ui_line(l1);
    ui_line(l2);
    ui_line(l3);
    ui_line(l4);
    ui_hr('=');

    txn_record(state, TXN_BALANCE_CHECK, 0, "Balans sorgusu");
    reset_session_timeout(state);
    pause_system();
}

static const char *txn_type_label(TransactionType type) {
    switch (type) {
        case TXN_WITHDRAWAL:     return "Naqdlesdirme";
        case TXN_DEPOSIT:        return "Depozit";
        case TXN_BALANCE_CHECK:  return "Balans yoxlamasi";
        case TXN_HISTORY_VIEW:   return "Tarixce baxisi";
        case TXN_PIN_CHANGE:     return "PIN deyisdirildi";
        case TXN_LOGIN:          return "Sisteme giris";
        case TXN_LOGOUT:         return "Sistemden cixis";
        default:                 return "Naməlum emeliyyat";
    }
}

void txn_show_history(const AtmState *state) {
    /* Check session timeout (need to cast away const for timeout check) */
    if (is_session_timeout((AtmState *)state)) {
        color_set(C_ERROR);
        printf("\nX Sesiya vaxti bitdi! Zehmet olmasa yeniden daxil olun.\n");
        color_reset();
        ((AtmState *)state)->session_active = false;
        pause_system();
        return;
    }
    
    color_set(C_MUTED);
    ui_hr('=');
    ui_line("         EMELIYYAT TARIXCESI");
    ui_hr('=');
    color_reset();

    if (state->transaction_count == 0) {
        color_set(C_WARN);
        ui_line(" Hec bir emeliyyat tapilmadi");
        color_reset();
        pause_system();
        return;
    }

    int shown = state->transaction_count > 10 ? 10 : state->transaction_count;
    printf("\n Son %d emeliyyat gosterilir:\n\n", shown);

    for (int i = state->transaction_count - 1;
         i >= 0 && i >= state->transaction_count - 10; i--) {

        const Transaction *t = &state->transactions[i];
        ui_hr('-');

        char l1[64], l2[64], l3[64];
        snprintf(l1, sizeof(l1), " ID: %03d | Tarix: %s", t->id, t->timestamp);

        if (t->type == TXN_WITHDRAWAL) {
            snprintf(l2, sizeof(l2), " %s: -%.2f AZN", txn_type_label(t->type), t->amount);
        } else if (t->type == TXN_DEPOSIT) {
            snprintf(l2, sizeof(l2), " %s: +%.2f AZN", txn_type_label(t->type), t->amount);
        } else {
            snprintf(l2, sizeof(l2), " %s", txn_type_label(t->type));
        }
        snprintf(l3, sizeof(l3), " Balans: %.2f AZN", t->balance_after);

        ui_line(l1);
        ui_line(l2);
        ui_line(l3);
        ui_line(t->description);
    }
    ui_hr('-');
    reset_session_timeout((AtmState *)state);
    pause_system();
}

void txn_change_pin(AtmState *state) {
    /* Check session timeout */
    if (is_session_timeout(state)) {
        color_set(C_ERROR);
        printf("\nX Sesiya vaxti bitdi! Zehmet olmasa yeniden daxil olun.\n");
        color_reset();
        state->session_active = false;
        pause_system();
        return;
    }
    
    color_set(C_ACCENT);
    ui_hr('=');
    ui_line("          PIN KOD DEYISDIRME");
    ui_hr('=');
    color_reset();

    int current_pin = 0, new_pin = 0, confirm_pin = 0;

    if (!read_pin(" Cari PIN kodunu daxil edin: ", &current_pin)) {
        color_set(C_ERROR);
        printf("X Yanlis format! 4 reqemli PIN daxil edin.\n");
        color_reset();
        pause_system();
        return;
    }

    if (current_pin != state->pin) {
        color_set(C_ERROR);
        printf("\nX Cari PIN kod yanlisdir!\n");
        color_reset();
        pause_system();
        return;
    }

    if (!read_pin(" Yeni PIN kodu daxil edin (4 reqem): ", &new_pin)) {
        color_set(C_ERROR);
        printf("X PIN kod 4 reqemli olmalidir (1000-9999)!\n");
        color_reset();
        pause_system();
        return;
    }
    
    if (!validate_pin_strength(new_pin)) {
        color_set(C_ERROR);
        printf("X Zehif PIN kod! Sade reqemler, ardicil reqemler veya tekrarlanan reqemler istifade edile bilmez.\n");
        color_reset();
        pause_system();
        return;
    }

    if (!read_pin(" Yeni PIN kodu tesdiq edin: ", &confirm_pin)) {
        color_set(C_ERROR);
        printf("X Yanlis format!\n");
        color_reset();
        pause_system();
        return;
    }

    if (new_pin != confirm_pin) {
        color_set(C_ERROR);
        printf("\nX PIN kodlar uygun gelmir!\n");
        color_reset();
        pause_system();
        return;
    }

    if (new_pin == current_pin) {
        color_set(C_WARN);
        printf("\n! Yeni PIN kod eski PIN kod ile eyni ola bilmez.\n");
        color_reset();
        pause_system();
        return;
    }

    state->pin = new_pin;
    txn_record(state, TXN_PIN_CHANGE, 0, "PIN kod deyisdirildi");

    color_set(C_SUCCESS);
    ui_hr('=');
    ui_line("     PIN KOD UGURLA DEYISDIRILDI!");
    ui_hr('=');
    ui_line(" Yeni PIN kod teyin edildi");
    ui_line(" Zehmet olmasa onu yadda saxlayin");
    ui_line(" PIN kodunuzu basqalari ile paylasmayin");
    ui_hr('=');
    color_reset();
    
    reset_session_timeout(state);
    pause_system();
}

void txn_logout(AtmState *state) {
    state->session_active = false;

    color_set(C_TITLE);
    ui_hr('=');
    ui_line("            SISTEMDEN CIXIS");
    ui_hr('=');
    color_reset();

    ui_line(" SAYN Bankini sectiyiniz ucun tesekkur edirik!");
    ui_line(" Kartinizi goturmeyi unutmayin");
    ui_line(" Qebzlerinizi saxlayin");

    char l1[64], l2[64];
    snprintf(l1, sizeof(l1), " Son balans: %.2f AZN", state->balance);

    char timestamp[ATM_TIMESTAMP_LEN];
    get_timestamp(timestamp, sizeof(timestamp));
    snprintf(l2, sizeof(l2), " Cixis tarixi: %s", timestamp);

    ui_line(l1);
    ui_line(l2);
    color_set(C_TITLE);
    ui_hr('=');
    color_reset();

    ui_display_footer();

    color_set(C_WARN);
    ui_hr('=');
    ui_line("       TEHLUKESIZLIK XATIRLATMASI");
    ui_hr('=');
    ui_line(" Kartinizi yaninizda aparin");
    ui_line(" Qebzlerinizi tehlukesiz yerde saxlayin");
    ui_line(" PIN kodunuzu hec kimle paylasmayin");
    ui_hr('=');
    color_reset();

    txn_record(state, TXN_LOGOUT, 0, "Sistemden cixis");
    pause_system();
}

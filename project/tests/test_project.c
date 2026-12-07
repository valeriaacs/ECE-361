#include <assert.h> /* assert */
#include <math.h>   /* fabsf() for floating-point comparisons */
#include <stdio.h>  /* printf, fprintf */
#include <string.h> /* memset */

#include "../fsm.h"    /* FSM states, events, actions, fsm_step() */
#include "../store.h"  /* Primary BST store interface */
#include "../aux.h"    /* Auxiliary S4 hash table interface */
#include "../report.h" /* Report generation header */

/* Tracks total failed assertions across all unit test functions */
static int failures = 0;

/* Non-aborting assertion macro: logs file/line on failure and increments `failures` */
#define CHECK(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL: %s (%s:%d)\n", (msg), __FILE__, __LINE__); \
        failures++; \
    } \
} while (0)

/* Helper constructor that builds a zero-initialized record_t for unit testing */
static record_t make_rec(time_t ts, float temp, float rh, state_t st) {
    record_t r;
    memset(&r, 0, sizeof(r));
    r.reading.timestamp = ts;
    r.reading.temp_c = temp;
    r.reading.rh_pct = rh;
    r.state = (int)st;
    r.status = (uint32_t)st;
    return r;
}

/* Verifies core FSM state transitions and terminal BREACHED lock-in */
static void test_fsm(void) {
    action_t act = ACTION_NONE;
    state_t s = STATE_SEALED;

    /* ARRIVE before departure must be ignored */
    s = fsm_step(s, EVENT_ARRIVE, &act);
    CHECK(s == STATE_SEALED && act == ACTION_NONE, "ARRIVE in SEALED ignored");

    /* DEPART starts logging and enters IN_TRANSIT */
    s = fsm_step(s, EVENT_DEPART, &act);
    CHECK(s == STATE_IN_TRANSIT && act == ACTION_START_LOG, "DEPART enters IN_TRANSIT");

    /* Out-of-range temperature moves to EXCURSION and starts excursion count */
    s = fsm_step(s, EVENT_TEMP_OUT_OF_RANGE, &act);
    CHECK(s == STATE_EXCURSION && act == ACTION_INC_EXCURSION, "Out of range enters EXCURSION");

    /* Returning to safe temperature moves to RECOVERED and resets recovery timer */
    s = fsm_step(s, EVENT_TEMP_IN_RANGE, &act);
    CHECK(s == STATE_RECOVERED && act == ACTION_RESET_RECOVERY, "Back in range enters RECOVERED");

    /* Completing 60 safe ticks returns shipment to normal IN_TRANSIT */
    s = fsm_step(s, EVENT_RECOVERY_COMPLETE, &act);
    CHECK(s == STATE_IN_TRANSIT, "Recovery complete returns to IN_TRANSIT");

    /* Exceeding 300 excursion ticks transitions permanently to BREACHED */
    s = fsm_step(s, EVENT_BREACH_EXCEEDED, &act);
    CHECK(s == STATE_BREACHED && act == ACTION_REJECT, "Breach exceeded locks BREACHED");

    /* Subsequent safe temperatures cannot undo BREACHED */
    s = fsm_step(s, EVENT_TEMP_IN_RANGE, &act);
    CHECK(s == STATE_BREACHED, "BREACHED ignores recovery");
}

/* Verifies BST insertion, height calculation, lookup, and K1 duplicate overwrite */
static void test_store_bst(void) {
    store_t *st = store_create();
    CHECK(st != NULL, "store_create succeeds");
    CHECK(store_count(st) == 0 && store_height(st) == 0, "empty store has count/height 0");

    /* Insert out-of-order timestamps to build a balanced BST of height 2 */
    record_t r2 = make_rec(200, 5.0f, 50.0f, STATE_IN_TRANSIT);
    record_t r1 = make_rec(100, 4.0f, 48.0f, STATE_SEALED);
    record_t r3 = make_rec(300, 6.0f, 52.0f, STATE_IN_TRANSIT);

    CHECK(store_insert(st, &r2), "insert ts 200");
    CHECK(store_insert(st, &r1), "insert ts 100");
    CHECK(store_insert(st, &r3), "insert ts 300");

    CHECK(store_count(st) == 3, "store count is 3");
    CHECK(store_height(st) == 2, "balanced 3-node BST height is 2");

    /* Verify exact match and missing-key lookup behavior */
    const record_t *found = store_find(st, 100);
    CHECK(found != NULL && fabsf(found->reading.temp_c - 4.0f) < 0.01f, "store_find finds ts 100");
    CHECK(store_find(st, 999) == NULL, "store_find returns NULL for missing ts");

    /* K1: duplicate timestamp overwrites rather than increasing count */
    record_t r2_upd = make_rec(200, 7.5f, 55.0f, STATE_IN_TRANSIT);
    CHECK(store_insert(st, &r2_upd), "overwrite existing ts 200");
    CHECK(store_count(st) == 3, "count remains 3 after K1 overwrite");
    found = store_find(st, 200);
    CHECK(found != NULL && fabsf(found->reading.temp_c - 7.5f) < 0.01f, "updated value stored");

    store_destroy(st); /* Free all BST nodes before test exit */
}

/* Verifies S4 hash table bucket distribution, tick counting, and per-state lookup */
static void test_aux_hash_table(void) {
    aux_t *aux = aux_create(5);
    CHECK(aux != NULL, "aux_create(5) succeeds");
    CHECK(aux_used_buckets(aux) == 0, "initial used buckets is 0");

    /* Record ticks across all 5 states */
    record_t r0 = make_rec(10, 5.0f, 50.0f, STATE_SEALED);
    record_t r1 = make_rec(11, 4.0f, 50.0f, STATE_IN_TRANSIT);
    record_t r2 = make_rec(12, 9.5f, 55.0f, STATE_EXCURSION);
    record_t r3 = make_rec(13, 3.0f, 50.0f, STATE_RECOVERED);
    record_t r4 = make_rec(14, 10.0f, 60.0f, STATE_BREACHED);

    CHECK(aux_record(aux, STATE_SEALED, &r0), "record SEALED");
    CHECK(aux_record(aux, STATE_IN_TRANSIT, &r1), "record IN_TRANSIT");
    CHECK(aux_record(aux, STATE_EXCURSION, &r2), "record EXCURSION");
    CHECK(aux_record(aux, STATE_RECOVERED, &r3), "record RECOVERED");
    CHECK(aux_record(aux, STATE_BREACHED, &r4), "record BREACHED");

    /* Knuth multiplicative hash mod 5 maps states 0..4 into 5 distinct buckets */
    CHECK(aux_used_buckets(aux) == 5, "all 5 buckets populated across 5 states");
    CHECK(aux_total_count(aux) == 5, "total tick count matches 5");

    /* Verify lookup retrieves per-state min/max/count aggregates */
    const aux_entry_t *exc = aux_lookup(aux, STATE_EXCURSION);
    CHECK(exc != NULL && exc->count == 1 && fabsf(exc->max_temp_c - 9.5f) < 0.01f,
          "aux_lookup returns EXCURSION aggregate");

    aux_destroy(aux); /* Free all chains and bucket array */
}

/* Unit test suite entry point: runs all module tests and returns 0 only if all pass */
int main(void) {
    test_fsm();
    test_store_bst();
    test_aux_hash_table();

    if (failures == 0) {
        printf("ALL PROJECT UNIT TESTS PASSED\n");
        return 0;
    }
    fprintf(stderr, "%d test(s) failed\n", failures);
    return 1;
}
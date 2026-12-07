#include <stddef.h> /* NULL */
#include "fsm.h"    /* state_t, event_t, action_t, transition_t, STATE_COUNT, EVENT_COUNT */

/*
- 2D Transition Table indexed by [current_state][event].
 *
- Design decisions where the specification is silent:
-  - ARRIVE while SEALED: ignored (shipment has not departed yet).
-  - DEPART pressed after departure: ignored (already in transit/logged).
-  - ARRIVE while EXCURSION: transitions to BREACHED (rejected if delivered
-    while actively out of the 2.0 to 8.0 C safe range).
-  - ARRIVE while IN_TRANSIT or RECOVERED: stops logging and retains state.
-  - BREACHED: terminal state; subsequent temperature/timer events do not
-    clear the rejection, though ARRIVE still stops logging.
 */
static const transition_t transition_table[STATE_COUNT][EVENT_COUNT] = {
    /* Box packed, waiting for DEPART switch press */
    [STATE_SEALED] = {
        [EVENT_DEPART]            = { STATE_IN_TRANSIT, ACTION_START_LOG }, /* Begins trip and enables logging */
        [EVENT_ARRIVE]            = { STATE_SEALED,     ACTION_NONE },      /* Ignored: cannot arrive before departing */
        [EVENT_TEMP_IN_RANGE]     = { STATE_SEALED,     ACTION_NONE },      /* Ignored until shipment departs */
        [EVENT_TEMP_OUT_OF_RANGE] = { STATE_SEALED,     ACTION_NONE },      /* Ignored until shipment departs */
        [EVENT_RECOVERY_COMPLETE] = { STATE_SEALED,     ACTION_NONE },
        [EVENT_BREACH_EXCEEDED]   = { STATE_SEALED,     ACTION_NONE },
    },

    /* Actively shipping and within safe temperature range (2.0 to 8.0 C) */
    [STATE_IN_TRANSIT] = {
        [EVENT_DEPART]            = { STATE_IN_TRANSIT, ACTION_NONE },          /* Duplicate DEPART ignored */
        [EVENT_ARRIVE]            = { STATE_IN_TRANSIT, ACTION_STOP_LOG },      /* Normal delivery: stops logging, keeps IN_TRANSIT */
        [EVENT_TEMP_IN_RANGE]     = { STATE_IN_TRANSIT, ACTION_NONE },          /* Remains safely in transit */
        [EVENT_TEMP_OUT_OF_RANGE] = { STATE_EXCURSION,  ACTION_INC_EXCURSION }, /* Enters excursion and counts first out-of-range tick */
        [EVENT_RECOVERY_COMPLETE] = { STATE_IN_TRANSIT, ACTION_NONE },
        [EVENT_BREACH_EXCEEDED]   = { STATE_BREACHED,   ACTION_REJECT },        /* Safety fallback if cumulative excursion > 300 ticks */
    },

    /* Temperature is outside safe range (< 2.0 C or > 8.0 C) */
    [STATE_EXCURSION] = {
        [EVENT_DEPART]            = { STATE_EXCURSION,  ACTION_NONE },
        [EVENT_ARRIVE]            = { STATE_BREACHED,   ACTION_REJECT },        /* Delivered while actively out of range -> rejected */
        [EVENT_TEMP_IN_RANGE]     = { STATE_RECOVERED,  ACTION_RESET_RECOVERY },/* Back in range: enters RECOVERED with recovery_ticks = 1 */
        [EVENT_TEMP_OUT_OF_RANGE] = { STATE_EXCURSION,  ACTION_INC_EXCURSION }, /* Still out of range: increments cumulative excursion ticks */
        [EVENT_RECOVERY_COMPLETE] = { STATE_EXCURSION,  ACTION_NONE },
        [EVENT_BREACH_EXCEEDED]   = { STATE_BREACHED,   ACTION_REJECT },        /* Total excursion ticks > 300 -> permanent BREACHED */
    },

    /* Back within 2.0 to 8.0 C after an excursion; counting 60 ticks to recover */
    [STATE_RECOVERED] = {
        [EVENT_DEPART]            = { STATE_RECOVERED,  ACTION_NONE },
        [EVENT_ARRIVE]            = { STATE_RECOVERED,  ACTION_STOP_LOG },      /* Delivered safely after excursion -> accepted */
        [EVENT_TEMP_IN_RANGE]     = { STATE_RECOVERED,  ACTION_INC_RECOVERY },  /* Another consecutive safe tick toward 60-tick threshold */
        [EVENT_TEMP_OUT_OF_RANGE] = { STATE_EXCURSION,  ACTION_INC_EXCURSION }, /* Relapse: returns to EXCURSION, resets recovery_ticks to 0 */
        [EVENT_RECOVERY_COMPLETE] = { STATE_IN_TRANSIT, ACTION_NONE },          /* 60 consecutive safe ticks reached -> fully IN_TRANSIT */
        [EVENT_BREACH_EXCEEDED]   = { STATE_BREACHED,   ACTION_REJECT },
    },

    /* Cumulative out-of-range time exceeded 300 ticks; shipment rejected */
    [STATE_BREACHED] = {
        [EVENT_DEPART]            = { STATE_BREACHED,   ACTION_NONE },
        [EVENT_ARRIVE]            = { STATE_BREACHED,   ACTION_STOP_LOG },      /* Stops logging on arrival, but remains BREACHED */
        [EVENT_TEMP_IN_RANGE]     = { STATE_BREACHED,   ACTION_NONE },          /* Terminal state: safe temps cannot undo a breach */
        [EVENT_TEMP_OUT_OF_RANGE] = { STATE_BREACHED,   ACTION_NONE },
        [EVENT_RECOVERY_COMPLETE] = { STATE_BREACHED,   ACTION_NONE },
        [EVENT_BREACH_EXCEEDED]   = { STATE_BREACHED,   ACTION_NONE },
    },
};

/**
- Looks up (current, event) in the transition table.
- Guards against out-of-bounds enum values by returning the current state
- with ACTION_NONE.
 */
state_t fsm_step(state_t current, event_t event, action_t *action_out) {
    /* Bounds check prevents out-of-range array indexing if invalid enum values are passed */
    if (current < 0 || current >= STATE_COUNT ||
        event < 0 || event >= EVENT_COUNT) {
        if (action_out != NULL) {
            *action_out = ACTION_NONE;
        }
        return current;
    }

    /* O(1) table lookup for next state and associated side-effect action */
    transition_t t = transition_table[current][event];
    /* Write output action only if caller provided a non-NULL pointer */
    if (action_out != NULL) {
        *action_out = t.action;
    }
    return t.next_state;
}

/**
- Returns the human-readable string identifier for a state_t value.
 */
const char *fsm_state_name(state_t state) {
    /* Maps enum state_t to static string literals for trace and report printing */
    switch (state) {
        case STATE_SEALED:     return "SEALED";
        case STATE_IN_TRANSIT: return "IN_TRANSIT";
        case STATE_EXCURSION:  return "EXCURSION";
        case STATE_RECOVERED:  return "RECOVERED";
        case STATE_BREACHED:   return "BREACHED";
        default:               return "UNKNOWN";
    }
}

/**
- Returns the human-readable string identifier for an event_t value.
 */
const char *fsm_event_name(event_t event) {
    /* Maps enum event_t to static string literals for debugging and logging */
    switch (event) {
        case EVENT_DEPART:            return "DEPART";
        case EVENT_ARRIVE:            return "ARRIVE";
        case EVENT_TEMP_IN_RANGE:     return "TEMP_IN_RANGE";
        case EVENT_TEMP_OUT_OF_RANGE: return "TEMP_OUT_OF_RANGE";
        case EVENT_RECOVERY_COMPLETE: return "RECOVERY_COMPLETE";
        case EVENT_BREACH_EXCEEDED:   return "BREACH_EXCEEDED";
        default:                      return "UNKNOWN";
    }
}
#ifndef FSM_H
#define FSM_H

#include <stdbool.h> /* bool */
#include <stdint.h>  /* fixed-width integer types */

/* Device states  */
typedef enum {
    STATE_SEALED = 0,   /* Initial state: package sealed, awaiting DEPART switch */
    STATE_IN_TRANSIT,   /* Actively shipping and within safe 2.0 to 8.0 C temperature range */
    STATE_EXCURSION,    /* Temperature is outside safe 2.0 to 8.0 C range */
    STATE_RECOVERED,    /* Back in 2.0 to 8.0 C range after excursion; counting toward 60-tick recovery */
    STATE_BREACHED,     /* Terminal rejected state (> 300 cumulative excursion ticks or arrived in EXCURSION) */
    STATE_COUNT         /* Sentinel value equal to total number of states (5); used for table/bucket sizing */
} state_t;

/* Events the state machine reacts to */
typedef enum {
    EVENT_DEPART = 0,           /* Rising edge on DEPART switch (0x1) */
    EVENT_ARRIVE,               /* Rising edge on ARRIVE switch (0x2) */
    EVENT_TEMP_IN_RANGE,        /* Sensor temperature is within [2.0, 8.0] C */
    EVENT_TEMP_OUT_OF_RANGE,    /* Sensor temperature is < 2.0 C or > 8.0 C */
    EVENT_RECOVERY_COMPLETE,    /* 60 consecutive in-range ticks completed while in STATE_RECOVERED */
    EVENT_BREACH_EXCEEDED,      /* Cumulative excursion ticks exceeded 300-tick maximum */
    EVENT_COUNT                 /* Sentinel value equal to total number of events (6); sizes transition table */
} event_t;

/* Actions triggered by state transitions */
typedef enum {
    ACTION_NONE = 0,        /* No counter or logging state change required */
    ACTION_START_LOG,       /* Begin active logging upon departure */
    ACTION_STOP_LOG,        /* Stop active logging upon safe arrival */
    ACTION_RESET_RECOVERY,  /* Enter recovery: set recovery_ticks = 1 on first safe tick after excursion */
    ACTION_INC_EXCURSION,   /* Increment cumulative excursion ticks and reset recovery_ticks = 0 */
    ACTION_INC_RECOVERY,    /* Increment consecutive recovery ticks while in STATE_RECOVERED */
    ACTION_REJECT           /* Mark shipment rejected / breached and stop normal transit */
} action_t;

/* Single cell in the transition table */
typedef struct {
    state_t next_state; /* State the FSM transitions into */
    action_t action;    /* Side-effect action returned to main loop to update counters/flags */
} transition_t;

/**
- fsm_step() - looks up (state, event) in the transition table, optionally
- outputs the associated action via *action_out, and returns the next state.
- Assumes current and event are valid enum values; out-of-bounds inputs leave
- state unchanged and output ACTION_NONE.
 */
state_t fsm_step(state_t current, event_t event, action_t *action_out);

/**
- fsm_state_name() - returns a printable string name for a state.
- Returns "UNKNOWN" if state is outside [0, STATE_COUNT - 1].
 */
const char *fsm_state_name(state_t state);

/**
- fsm_event_name() - returns a printable string name for an event.
- Returns "UNKNOWN" if event is outside [0, EVENT_COUNT - 1].
 */
const char *fsm_event_name(event_t event);

#endif /* FSM_H */
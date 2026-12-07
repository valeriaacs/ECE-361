#define _POSIX_C_SOURCE 200809L 

#include <ctype.h>   
#include <stdbool.h>
#include <stdint.h>  
#include <stdio.h>   
#include <stdlib.h>  
#include <string.h> 
#include <time.h> 

#include "iom361_r4.h" /* Simulated hardware registers and initialization */
#include "sensor.h"   /* sensor_read() */
#include "fsm.h"       /* state_t, event_t, action_t, fsm_step(), fsm_state_name() */
#include "store.h"     /* Primary BST store (store_create, store_insert, store_destroy) */
#include "aux.h"       /* Auxiliary S4 hash table (aux_create, aux_record, aux_destroy) */
#include "report.h"    /* report_generate() for --report summary output */

/* Switch and LED bit masks */
#define SW_DEPART_MASK       (1u << 0) /* Bit 0 (0x1): DEPART push-button switch */
#define SW_ARRIVE_MASK       (1u << 1) /* Bit 1 (0x2): ARRIVE push-button switch */

#define LED_IN_RANGE_MASK    (1u << 0) /* Bit 0 (0x1): Green status LED (temperature in safe range) */
#define LED_EXCURSION_MASK   (1u << 1) /* Bit 1 (0x2): Amber status LED (temperature out of range) */
#define LED_REJECT_MASK      (1u << 2) /* Bit 2 (0x4): Red status LED (shipment breached / rejected) */

/* Safe temperature bounds in degrees C */
#define TEMP_MIN_SAFE        2.0f      /* Minimum acceptable cold-chain temperature */
#define TEMP_MAX_SAFE        8.0f      /* Maximum acceptable cold-chain temperature */

/* Operating rule thresholds (in ticks / seconds) */
#define RECOVERY_TICKS_REQ   60        /* Consecutive safe ticks required to return from RECOVERED to IN_TRANSIT */
#define BREACH_TICKS_MAX     300       /* Maximum cumulative excursion ticks allowed before permanent BREACHED */

/* Status word bit layout:
-  bits [2:0] : state (3 bits)
-  bit  [3]   : IN_RANGE (1 bit)
-  bit  [4]   : EXCURSION_LAMP (1 bit)
-  bit  [5]   : REJECT (1 bit)
-  bit  [6]   : shipment arrived (1 bit)
 */
static uint32_t pack_status_word(state_t state, uint32_t leds, bool arrived) {
    uint32_t status = 0;
    status |= ((uint32_t)state & 0x7u);             /* Mask low 3 bits for state enum (0..4) */
    if (leds & LED_IN_RANGE_MASK)  status |= (1u << 3); /* Set bit 3 if IN_RANGE LED is lit */
    if (leds & LED_EXCURSION_MASK) status |= (1u << 4); /* Set bit 4 if EXCURSION LED is lit */
    if (leds & LED_REJECT_MASK)    status |= (1u << 5); /* Set bit 5 if REJECT LED is lit */
    if (arrived)                   status |= (1u << 6); /* Set bit 6 once ARRIVE switch has triggered */
    return status;
}

/* Distinct RGB LED color per state */
static uint32_t rgb_for_state(state_t state) {
    /* build_rgb_reg(enable, R, G, B) packs 8-bit RGB channels into hardware register format */
    switch (state) {
        case STATE_SEALED:     return build_rgb_reg(1, 0,   0,   255); /* Blue */
        case STATE_IN_TRANSIT: return build_rgb_reg(1, 0,   255, 0);   /* Green */
        case STATE_EXCURSION:  return build_rgb_reg(1, 255, 165, 0);   /* Amber */
        case STATE_RECOVERED:  return build_rgb_reg(1, 0,   255, 255); /* Cyan */
        case STATE_BREACHED:   return build_rgb_reg(1, 255, 0,   0);   /* Red */
        default:               return build_rgb_reg(0, 0,   0,   0);   /* Off */
    }
}

/* Single scheduled change from a scenario file */
typedef struct {
    long tick;         /* Tick offset (seconds since start_time) when inputs change */
    float temp_c;      /* Simulated sensor temperature in Celsius */
    float rh_pct;      /* Simulated sensor relative humidity percentage */
    uint32_t switches; /* Simulated switch bitmask (0x1 = DEPART, 0x2 = ARRIVE) */
} scenario_step_t;

/* Dynamically resized array holding all parsed steps from a scenario file */
typedef struct {
    time_t start_time;      /* Unix epoch start timestamp parsed from "start <ts>" */
    scenario_step_t *steps; /* Heap-allocated array of scheduled scenario steps */
    size_t count;           /* Number of valid steps stored in array */
    size_t capacity;        /* Allocated capacity of steps array */
} scenario_t;

/* Frees the heap-allocated step array inside scenario_t and resets fields */
static void scenario_free(scenario_t *sc) {
    if (sc != NULL) {
        free(sc->steps);
        sc->steps = NULL;
        sc->count = 0;
        sc->capacity = 0;
    }
}

/* Parses a scenario file into `sc`; returns false and frees memory on error */
static bool scenario_load(const char *path, scenario_t *sc) {
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        perror("fopen");
        return false;
    }

    memset(sc, 0, sizeof(*sc)); /* Zero-initialize struct fields */
    bool got_start = false;
    char line[256];

    while (fgets(line, sizeof(line), fp) != NULL) {
        /* Strip inline comments */
        char *hash = strchr(line, '#');
        if (hash != NULL) {
            *hash = '\0';
        }

        /* Skip leading whitespace */
        char *p = line;
        while (*p != '\0' && isspace((unsigned char)*p)) {
            p++;
        }
        /* Skip blank or comment-only lines */
        if (*p == '\0') {
            continue;
        }

        /* First non-empty line must be "start <unix_timestamp>" */
        if (!got_start) {
            long long ts = 0;
            if (sscanf(p, "start %lld", &ts) == 1) {
                sc->start_time = (time_t)ts;
                got_start = true;
                continue;
            } else {
                fprintf(stderr, "Expected 'start <timestamp>' first in %s\n", path);
                fclose(fp);
                scenario_free(sc);
                return false;
            }
        }

        /* Parse "<tick> <temp_c> <rh_pct> <hex_switches>" */
        long tick = 0;
        float temp = 0.0f;
        float rh = 0.0f;
        unsigned int sw = 0;
        if (sscanf(p, "%ld %f %f %x", &tick, &temp, &rh, &sw) == 4) {
            /* Double array capacity whenever full */
            if (sc->count == sc->capacity) {
                size_t new_cap = (sc->capacity == 0) ? 16 : sc->capacity * 2;
                scenario_step_t *tmp = realloc(sc->steps, new_cap * sizeof(*tmp));
                if (tmp == NULL) {
                    fclose(fp);
                    scenario_free(sc); /* Free previously allocated steps before failing */
                    return false;
                }
                sc->steps = tmp;
                sc->capacity = new_cap;
            }
            sc->steps[sc->count].tick = tick;
            sc->steps[sc->count].temp_c = temp;
            sc->steps[sc->count].rh_pct = rh;
            sc->steps[sc->count].switches = (uint32_t)sw;
            sc->count++;
        }
    }

    fclose(fp);
    /* Require both a valid start timestamp and at least one step */
    if (!got_start || sc->count == 0) {
        fprintf(stderr, "Scenario file %s is empty or missing start time\n", path);
        scenario_free(sc);
        return false;
    }
    return true;
}

/* Formats Unix epoch `ts` as "YYYY-MM-DD HH:MM:SS" in UTC */
static void format_utc_timestamp(time_t ts, char *buf, size_t len) {
    struct tm *utc = gmtime(&ts);
    if (utc != NULL) {
        strftime(buf, len, "%Y-%m-%d %H:%M:%S", utc);
    } else {
        snprintf(buf, len, "0000-00-00 00:00:00");
    }
}

int main(int argc, char *argv[]) {
    /* Require scenario file argument; optional second argument "--report" */
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <scenario.txt> [--report]\n", argv[0]);
        return 1;
    }

    const char *scenario_path = argv[1];
    bool report_only = (argc >= 3 && strcmp(argv[2], "--report") == 0);

    /* Load scenario script from disk */
    scenario_t sc;
    if (!scenario_load(scenario_path, &sc)) {
        return 1;
    }

    /* Initialize simulated I/O board (2 switches, 3 LEDs) */
    int rc = 0;
    uint32_t *base = iom361_initialize(2, 3, &rc);
    if (base == NULL || rc != 0) {
        fprintf(stderr, "iom361_initialize failed: %d\n", rc);
        scenario_free(&sc);
        return 1;
    }

    /* Suppress emulator LED printing so stdout matches trace format cleanly */
    iom361_set_display(false);

    /* Allocate primary BST store (keyed by timestamp K1) */
    store_t *store = store_create();
    if (store == NULL) {
        fprintf(stderr, "Failed to allocate store\n");
        scenario_free(&sc);
        return 1;
    }

    /* Allocate auxiliary S4 hash table (5 buckets, keyed by state_t) */
    aux_t *aux = aux_create(5);
    if (aux == NULL) {
        fprintf(stderr, "Failed to allocate aux hash table\n");
        store_destroy(store); /* Clean up already-allocated store before exiting */
        scenario_free(&sc);
        return 1;
    }

    /* Device state & counters */
    state_t state = STATE_SEALED; /* Device always starts sealed before departure */
    uint32_t prev_sw = 0;         /* Previous tick's switch register for rising-edge detection */
    bool logging = false;         /* True once DEPART occurs and before ARRIVE occurs */
    bool arrived = false;         /* True once ARRIVE rising edge is detected */
    int total_excursion_ticks = 0;/* Cumulative ticks spent out of [2.0, 8.0] C */
    int recovery_ticks = 0;       /* Consecutive safe ticks since returning from EXCURSION */

    /* Hold initial sensor/switch values until a later scheduled step overwrites them */
    float cur_temp = sc.steps[0].temp_c;
    float cur_rh = sc.steps[0].rh_pct;
    uint32_t cur_sw = sc.steps[0].switches;

    long max_tick = sc.steps[sc.count - 1].tick; /* Final tick to simulate */
    size_t step_idx = 0;

    /* Main 1-Hz simulation loop from tick 0 through max_tick */
    for (long tick = 0; tick <= max_tick; tick++) {
        /* Apply any scheduled world changes at this tick */
        while (step_idx < sc.count && sc.steps[step_idx].tick == tick) {
            cur_temp = sc.steps[step_idx].temp_c;
            cur_rh = sc.steps[step_idx].rh_pct;
            cur_sw = sc.steps[step_idx].switches;
            step_idx++;
        }

        /* Drive simulated hardware inputs for this tick */
        _iom361_set_sensor1(cur_temp, cur_rh);
        _iom361_set_switches(cur_sw);

        /* Read hardware registers */
        reading_t reading;
        reading.timestamp = sc.start_time + (time_t)tick; /* Unique 1-second timestamp (K1) */
        if (sensor_read(base, &reading.temp_c, &reading.rh_pct) != 0) {
            fprintf(stderr, "sensor_read failed at tick %ld\n", tick);
            break;
        }

        /* Detect rising edges (0 -> 1 transitions) on switches */
        uint32_t sw = iom361_readReg(base, SWITCHES_REG, &rc);
        uint32_t rising = sw & ~prev_sw;
        prev_sw = sw;

        action_t action = ACTION_NONE;

        /* 1. Switch press events (rising edges) */
        if (rising & SW_DEPART_MASK) {
            state = fsm_step(state, EVENT_DEPART, &action);
            if (action == ACTION_START_LOG) {
                logging = true;
            }
        }

        if (rising & SW_ARRIVE_MASK) {
            state = fsm_step(state, EVENT_ARRIVE, &action);
            if (action == ACTION_STOP_LOG) {
                logging = false;
                arrived = true;
            } else if (action == ACTION_REJECT) {
                logging = false;
                arrived = true;
            }
        }

        /* 2. Temperature & duration rules while actively logging */
        bool in_range = (reading.temp_c >= TEMP_MIN_SAFE &&
                         reading.temp_c <= TEMP_MAX_SAFE);

        if (logging && !arrived) {
            event_t temp_ev = in_range ? EVENT_TEMP_IN_RANGE : EVENT_TEMP_OUT_OF_RANGE;
            state = fsm_step(state, temp_ev, &action);

            if (action == ACTION_INC_EXCURSION) {
                total_excursion_ticks++; /* Add to cumulative out-of-range total */
                recovery_ticks = 0;      /* Any excursion resets consecutive recovery progress */
                if (total_excursion_ticks > BREACH_TICKS_MAX) {
                    state = fsm_step(state, EVENT_BREACH_EXCEEDED, &action);
                }
            } else if (action == ACTION_RESET_RECOVERY) {
                recovery_ticks = 1;      /* First safe tick after excursion starts recovery count at 1 */
                if (recovery_ticks >= RECOVERY_TICKS_REQ) {
                    state = fsm_step(state, EVENT_RECOVERY_COMPLETE, &action);
                }
            } else if (action == ACTION_INC_RECOVERY) {
                recovery_ticks++;        /* Increment consecutive safe ticks in RECOVERED */
                if (recovery_ticks >= RECOVERY_TICKS_REQ) {
                    state = fsm_step(state, EVENT_RECOVERY_COMPLETE, &action);
                }
            }
        }

        /* 3. Update LEDs and RGB LED */
        uint32_t leds = 0;
        if (in_range) {
            leds |= LED_IN_RANGE_MASK;
        } else {
            leds |= LED_EXCURSION_MASK;
        }
        if (state == STATE_BREACHED) {
            leds |= LED_REJECT_MASK;
        }

        iom361_writeReg(base, LEDS_REG, leds, &rc);
        iom361_writeReg(base, RGB_LED_REG, rgb_for_state(state), &rc);

        /* 4. Pack status word, store record in BST, and aggregate in S4 hash table */
        uint32_t status = pack_status_word(state, leds, arrived);
        record_t rec = {
            .reading = reading,
            .state = (int)state,
            .status = status
        };
        store_insert(store, &rec);      /* Insert into primary BST keyed by timestamp */
        aux_record(aux, state, &rec);   /* Update per-state stats in auxiliary hash table */

        /* 5. Print trace line if not in --report mode */
        if (!report_only) {
            char ts_buf[32];
            format_utc_timestamp(reading.timestamp, ts_buf, sizeof(ts_buf));
            printf("%s state=%s temp=%.1f rh=%.1f leds=0x%X status=0x%08X\n",
                   ts_buf,
                   fsm_state_name(state),
                   reading.temp_c,
                   reading.rh_pct,
                   (unsigned)leds,
                   (unsigned)status);
        }

        /* Stop logging when ARRIVE occurs */
        if (arrived) {
            if (!report_only) {
                printf("VERDICT: %s\n", (state == STATE_BREACHED) ? "REJECTED" : "ACCEPTED");
            }
            break;
        }
    }

    /* Generate Q6 summary report if --report flag was passed */
    if (report_only) {
        report_generate(stdout, store, aux, state, total_excursion_ticks);
    }

    /* Free all heap resources in reverse allocation order before exiting */
    aux_destroy(aux);
    store_destroy(store);
    scenario_free(&sc);
    return 0;
}
#include "report.h" /* report_generate(), store_t, aux_t, state_t */

/* Accumulator struct passed via void *ctx during in-order BST traversal */
typedef struct {
    size_t records_seen; /* Total number of BST nodes visited during walk */
    time_t first_ts;     /* Earliest timestamp across all stored records */
    time_t last_ts;      /* Latest timestamp across all stored records */
    float min_temp;      /* Lowest temperature (C) across all stored records */
    float max_temp;      /* Highest temperature (C) across all stored records */
} store_summary_t;

/* Visitor callback invoked once per record during store_walk() */
static void summarize_record(const record_t *rec, void *ctx) {
    store_summary_t *sum = (store_summary_t *)ctx;

    /* Seed initial min/max bounds from the very first record visited */
    if (sum->records_seen == 0) {
        sum->first_ts = rec->reading.timestamp;
        sum->last_ts = rec->reading.timestamp;
        sum->min_temp = rec->reading.temp_c;
        sum->max_temp = rec->reading.temp_c;
    } else {
        /* Update timestamp bounds (in-order BST walk visits timestamps in ascending order) */
        if (rec->reading.timestamp < sum->first_ts) {
            sum->first_ts = rec->reading.timestamp;
        }
        if (rec->reading.timestamp > sum->last_ts) {
            sum->last_ts = rec->reading.timestamp;
        }
        /* Update overall trip temperature extremes */
        if (rec->reading.temp_c < sum->min_temp) {
            sum->min_temp = rec->reading.temp_c;
        }
        if (rec->reading.temp_c > sum->max_temp) {
            sum->max_temp = rec->reading.temp_c;
        }
    }
    sum->records_seen++;
}

/* Converts Unix epoch `ts` to a human-readable UTC timestamp string */
static void format_utc(time_t ts, char *buf, size_t len) {
    struct tm *utc = gmtime(&ts);
    if (utc != NULL) {
        strftime(buf, len, "%Y-%m-%d %H:%M:%S UTC", utc);
    } else {
        snprintf(buf, len, "0000-00-00 00:00:00 UTC");
    }
}

/* Generates the complete Q6 shipment report combining BST records and S4 hash stats */
void report_generate(FILE *out,
                     const store_t *store,
                     const aux_t *aux,
                     state_t final_state,
                     int total_excursion_ticks) {
    /* Guard against NULL stream or data structure pointers */
    if (out == NULL || store == NULL || aux == NULL) {
        return;
    }

    /* Walk the entire primary BST in-order (O(n)) to compute overall trip summary */
    store_summary_t sum = {0};
    store_walk(store, summarize_record, &sum);

    /* Format start and end timestamps into printable UTC buffers */
    char start_buf[32];
    char end_buf[32];
    format_utc(sum.first_ts, start_buf, sizeof(start_buf));
    format_utc(sum.last_ts, end_buf, sizeof(end_buf));

    /* Print header and overall trip metrics from BST and hash table metadata */
    fprintf(out, "=== COLD CHAIN SHIPMENT REPORT (DEVICE D) ===\n");
    fprintf(out, "Start Time      : %s\n", start_buf);
    fprintf(out, "End Time        : %s\n", end_buf);
    fprintf(out, "Total Ticks     : %zu (store=%zu, aux=%zu)\n",
            sum.records_seen, store_count(store), aux_total_count(aux));
    fprintf(out, "BST Height      : %zu\n", store_height(store));
    fprintf(out, "Hash Buckets    : %zu used\n", aux_used_buckets(aux));
    if (sum.records_seen > 0) {
        fprintf(out, "Temp Range (C)  : %.1f to %.1f\n", sum.min_temp, sum.max_temp);
    }
    fprintf(out, "Excursion Ticks : %d / 300 max\n", total_excursion_ticks);

    /* Print per-state breakdown table by querying the S4 hash table in O(1) per state */
    fprintf(out, "\n--- State Breakdown (S4 Hash Table) ---\n");
    fprintf(out, "%-12s %8s %12s %10s %10s\n",
            "STATE", "TICKS", "TRANSITIONS", "MIN_C", "MAX_C");

    for (int s = 0; s < STATE_COUNT; s++) {
        state_t st = (state_t)s;
        const aux_entry_t *entry = aux_lookup(aux, st); /* O(1) lookup for state `st` */
        if (entry != NULL) {
            /* State was visited at least once: print its recorded aggregates */
            fprintf(out, "%-12s %8zu %12zu %10.1f %10.1f\n",
                    fsm_state_name(st),
                    entry->count,
                    entry->transitions,
                    entry->min_temp_c,
                    entry->max_temp_c);
        } else {
            /* State was never entered during this shipment: print zeros and dashes */
            fprintf(out, "%-12s %8d %12d %10s %10s\n",
                    fsm_state_name(st), 0, 0, "-", "-");
        }
    }

    /* Final shipment acceptance verdict based on terminal state */
    fprintf(out, "\nVERDICT: %s\n",
            (final_state == STATE_BREACHED) ? "REJECTED" : "ACCEPTED");
}
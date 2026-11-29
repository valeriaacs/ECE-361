#include "report.h"

typedef struct {
    size_t records_seen;
    time_t first_ts;
    time_t last_ts;
    float min_temp;
    float max_temp;
} store_summary_t;

static void summarize_record(const record_t *rec, void *ctx) {
    store_summary_t *sum = (store_summary_t *)ctx;
    if (sum->records_seen == 0) {
        sum->first_ts = rec->reading.timestamp;
        sum->last_ts = rec->reading.timestamp;
        sum->min_temp = rec->reading.temp_c;
        sum->max_temp = rec->reading.temp_c;
    } else {
        if (rec->reading.timestamp < sum->first_ts) {
            sum->first_ts = rec->reading.timestamp;
        }
        if (rec->reading.timestamp > sum->last_ts) {
            sum->last_ts = rec->reading.timestamp;
        }
        if (rec->reading.temp_c < sum->min_temp) {
            sum->min_temp = rec->reading.temp_c;
        }
        if (rec->reading.temp_c > sum->max_temp) {
            sum->max_temp = rec->reading.temp_c;
        }
    }
    sum->records_seen++;
}

static void format_utc(time_t ts, char *buf, size_t len) {
    struct tm *utc = gmtime(&ts);
    if (utc != NULL) {
        strftime(buf, len, "%Y-%m-%d %H:%M:%S UTC", utc);
    } else {
        snprintf(buf, len, "0000-00-00 00:00:00 UTC");
    }
}

void report_generate(FILE *out,
                     const store_t *store,
                     const aux_t *aux,
                     state_t final_state,
                     int total_excursion_ticks) {
    if (out == NULL || store == NULL || aux == NULL) {
        return;
    }

    store_summary_t sum = {0};
    store_walk(store, summarize_record, &sum);

    char start_buf[32];
    char end_buf[32];
    format_utc(sum.first_ts, start_buf, sizeof(start_buf));
    format_utc(sum.last_ts, end_buf, sizeof(end_buf));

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
    fprintf(out, "\n--- State Breakdown (S4 Hash Table) ---\n");
    fprintf(out, "%-12s %8s %12s %10s %10s\n",
            "STATE", "TICKS", "TRANSITIONS", "MIN_C", "MAX_C");

    for (int s = 0; s < STATE_COUNT; s++) {
        state_t st = (state_t)s;
        const aux_entry_t *entry = aux_lookup(aux, st);
        if (entry != NULL) {
            fprintf(out, "%-12s %8zu %12zu %10.1f %10.1f\n",
                    fsm_state_name(st),
                    entry->count,
                    entry->transitions,
                    entry->min_temp_c,
                    entry->max_temp_c);
        } else {
            fprintf(out, "%-12s %8d %12d %10s %10s\n",
                    fsm_state_name(st), 0, 0, "-", "-");
        }
    }

    fprintf(out, "\nVERDICT: %s\n",
            (final_state == STATE_BREACHED) ? "REJECTED" : "ACCEPTED");
}
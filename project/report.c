#include "report.h"
#include <stdlib.h>

// Stores records selected within the requested time range
typedef struct {
    record_t *a;
    size_t n;
    time_t lo, hi;
} selection;

// Collects records whose timestamps fall within the selected time range
static void collect(const record_t *r, void *p) {
    selection *s = p;

    if (r->reading.timestamp >= s->lo && r->reading.timestamp <= s->hi)
        s->a[s->n++] = *r;
}

// Compares two records by timestamp for sorting
static int by_time(const void *a, const void *b) {
    time_t x = ((const record_t *)a)->reading.timestamp;
    time_t y = ((const record_t *)b)->reading.timestamp;

    return (x > y) - (x < y);
}

// Generates and prints a report of readings within the specified time range
int report_print(const store_t *s, time_t lo, time_t hi, FILE *out) {
    size_t n = store_count(s);

    if (lo > hi || !n) {
        fputs("No readings\n", out);
        return 0;
    }

    // Allocates memory to store the selected records
    selection q = {malloc(n * sizeof(record_t)), 0, lo, hi};
    if (!q.a) return -1;

    // Collects and sorts records by timestamp
    store_walk(s, collect, &q);
    qsort(q.a, q.n, sizeof(record_t), by_time);

    if (!q.n) fputs("No readings\n", out);

    // Prints each record with its timestamp, state and sensor readings
    for (size_t i = 0; i < q.n; i++) {
        record_t *r = &q.a[i];
        char b[32];

        struct tm *tm = gmtime(&r->reading.timestamp);

        if (!tm || !strftime(b, sizeof b, "%Y-%m-%d %H:%M:%S", tm)) {
            free(q.a);
            return -1;
        }

        fprintf(out, "%s state=%s temp=%.1f rh=%.1f\n",
                b, state_name(r->state), r->reading.temp, r->reading.rh);
    }

    // Frees the allocated memory after generating the report
    free(q.a);
    return 0;
}
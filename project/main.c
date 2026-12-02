#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <inttypes.h>
#include "iom361_r4.h"
#include "sensor.h"
#include "fsm.h"
#include "status.h"
#include "store.h"
#include "aux.h"
#include "clock.h"
#include "scenario.h"
#include "report.h"

#define N_SWITCHES 2
#define N_LEDS     3

// for interface with status module
static status_fields_t status_from(const dishwasher_t *d) {
    return (status_fields_t){
        .pump = d->pump, .heater = d->heater, .fan = d->fan,
        .paused = d->paused, .state = d->state,
    };
}

int main(int argc, char *argv[]) {
    if (argc < 2 || argc > 3 || (argc == 3 && strcmp(argv[2], "--report") != 0)) {
        fprintf(stderr, "usage: %s scenario.txt [--report]\n", argv[0]);
        return 1;
    }
    bool report_mode = (argc == 3);

    // load scenario
    static scenario_t s;    // static: kept off the stack
    int result = scenario_load(argv[1], &s);
    if (result == -1) {
        fprintf(stderr, "can't open %s\n", argv[1]);
        return 1;
    }
    if (result > 0) {
        fprintf(stderr, "line %d is wrong in file %s\n", result, argv[1]);
        return 1;
    }

    // initialize iom361 and turn off display (printing)
    int rc;
    uint32_t *base = iom361_initialize(N_SWITCHES, N_LEDS, &rc);
    if (base == NULL) {
        fprintf(stderr, "iom361_initialize failed: %d\n", rc);
        return 1;
    }
    iom361_set_display(false);

    // everything goto cleanup can reach is declared before the first goto
    int exit_code = 1;  // set to 1 so cleanup does not have to set it (many possible errors, 1 path to success)
    store_t *store = store_create();
    aux_buffer_t *buf = aux_create();
    dishwasher_t dw;
    sim_clock_t clk;
    long last_tick = s.lines[s.count - 1].tick;

    if (store == NULL || buf == NULL) {     // check memory allocation
        fprintf(stderr, "error: out of memory\n");
        goto cleanup;
    }
    fsm_init(&dw, s.lines[0].switches);     // IDLE, all outputs off, not paused, door at its tick-0 level
    clock_init(&clk, s.start);      // clock starts at start time

    // The tick loop:
    for (long tick = 0; tick <= last_tick; tick++) {
        const scenario_line_t *line = scenario_at(&s, tick);    // line in force
        if (line == NULL) {
            fprintf(stderr, "error: no scenario line in force at tick %ld\n", tick);
            goto cleanup;
        }
        _iom361_set_sensor1(line->temp_c, line->rh_pct);
        _iom361_set_switches(line->switches);

        // read sensors and switches
        reading_t reading;
        rc = sensor_read(base, clock_now(&clk), &reading);  // rounds converted register readings, timestamp = start + tick
        if (rc != 0) {
            fprintf(stderr, "error: sensor read failed with code %d at tick %ld\n", rc, tick);
            goto cleanup;
        }
        uint32_t switches = iom361_readReg(base, SWITCHES_REG, &rc);
        if (rc != 0) {
            fprintf(stderr, "error: switches read failed with code %d at tick %ld\n", rc, tick);
            goto cleanup;
        }

        // run fsm
        if (fsm_step(&dw, &reading, switches) != 0)
            fprintf(stderr, "error: fsm fault at tick %ld, outputs off, state IDLE\n", tick);

        // LEDs
        uint32_t leds = fsm_leds(&dw);  // saved in variable since written to register and printed in trace
        iom361_writeReg(base, LEDS_REG, leds, &rc);
        if (rc != 0) {
            fprintf(stderr, "error: LEDs write failed with code %d at tick %ld\n", rc, tick);
            goto cleanup;
        }
        iom361_writeReg(base, RGB_LED_REG, fsm_rgb(dw.state), &rc);
        if (rc != 0) {
            fprintf(stderr, "error: RGB LED write failed with code %d at tick %ld\n", rc, tick);
            goto cleanup;
        }

        // create snapshot (status word)
        status_fields_t fields = status_from(&dw);
        uint32_t word;
        if (status_pack(&fields, &word) != 0) {
            fprintf(stderr, "error: status pack failed at tick %ld\n", tick);
            goto cleanup;
        }

        // create record and update buffer
        record_t record = { .reading = reading, .current_state = dw.state, .status_word = word };
        if (store_insert(store, &record) != 0) {
            fprintf(stderr, "error: store insert failed at tick %ld\n", tick);
            goto cleanup;
        }
        if (aux_add(buf, &reading) != 0) {
            fprintf(stderr, "error: buffer add failed at tick %ld\n", tick);
            goto cleanup;
        }

        // trace if not creating report
        if (!report_mode) {
            char when[CLOCK_STR_SIZE];
            if (clock_format(reading.timestamp, when, sizeof when) != 0) {
                fprintf(stderr, "error: can't format time %lld\n", (long long)reading.timestamp);
                goto cleanup;
            }
            printf("%s state=%s temp=%.1f rh=%.1f leds=0x%" PRIx32 " status=0x%08" PRIx32 "\n",
                   when, fsm_state_name(dw.state), reading.temp_c, reading.rh_pct, leds, word);
        }

        // increment clock
        clock_tick(&clk);
    }
    if (report_mode && report_print(store, REPORT_W) != 0) {
        fprintf(stderr, "error: report failed\n");
        goto cleanup;
    }
    exit_code = 0;

// free when complete or upon error - NO MEMORY LEAKS
cleanup:
    store_destroy(store);
    aux_destroy(buf);
    return exit_code;
}

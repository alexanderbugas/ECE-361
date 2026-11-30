/*
 * main.c: ECE 361 project 18, Greenhouse vent
 *
 * Usage: ./vent scenarios/NAME.txt            one trace line per tick
 *        ./vent scenarios/NAME.txt --report   only the report (week 9)
 *
 * Replays a scenario file, as hw06/main.c does: for every tick from 0 to the
 * last one it sets the "world" from the line in force, reads the sensor and
 * the switch through the registers, runs the state machine, writes the LEDs
 * and the RGB LED from the state, stores a record, notes every vent movement
 * and storm event on the history stack, and prints one trace line. After the
 * last tick it prints the last 5 notes. The report (week 9) is not here yet.
 */

#include <stdio.h>          /* fopen, fclose, printf, fprintf */
#include <string.h>         /* strcmp */
#include "iom361_r4.h"      /* iom361_initialize, readReg, writeReg, build_rgb_reg, _iom361_set_... */
#include "sensor.h"         /* sensor_read, reading_t */
#include "scenario.h"       /* scenario_load, scenario_at, scenario_last_tick, scenario_time */
#include "fsm.h"            /* fsm_tick, fsm_leds, fsm_rgb, status_pack, state_name */
#include "store.h"          /* store_create, store_insert, store_destroy, record_t */
#include "aux.h"            /* aux_create, aux_push, aux_pop, aux_note_t */

#define NUM_SWITCHES 1      /* WIND_ALARM */
#define NUM_LEDS     2      /* MOTOR_OPEN, MOTOR_CLOSE */
#define LAST_NOTES   5      /* notes printed after the run (the sheet) */

static scenario_t sc;       /* the scenario lines; static: 1000 lines are too big for the stack */

/* after the run: a blank line, then up to LAST_NOTES notes, newest first, and
   a line if older notes were overwritten (README, "The logbook") */
static void print_history(aux_t *history) {
    size_t shown = aux_count(history) < LAST_NOTES ? aux_count(history) : LAST_NOTES;
    printf("\n");
    if (shown == 0) {                                           /* nothing moved and no storm */
        printf("no events\n");
        return;
    }
    printf("last %zu events, newest first:\n", shown);
    for (size_t i = 0; i < shown; i++) {
        aux_note_t note;
        aux_pop(history, &note);                                /* popping is fine: the run is over */
        char when[32];
        scenario_time(note.when, when, sizeof when);
        printf("%s action=%s cause=%s next=%s\n", when, action_name(note.action),
               event_name(note.cause), state_name(note.next));
    }
    if (aux_overwrote(history)) {
        printf("(older events were overwritten)\n");
    }
}

int main(int argc, char *argv[]) {

    int report = argc == 3 && strcmp(argv[2], "--report") == 0;    /* 1. the arguments */
    if (argc != 2 && !report) {
        fprintf(stderr, "usage: ./vent scenario.txt [--report]\n");
        return 1;
    }
    if (report) {                                               /*    the report arrives in week 9 */
        fprintf(stderr, "vent: --report is not written yet (week 9)\n");
        return 1;
    }

    FILE *in = fopen(argv[1], "r");                             /* 2. open and load the scenario */
    if (in == NULL) {
        fprintf(stderr, "cannot open %s\n", argv[1]);
        return 1;
    }
    int wrong = scenario_load(&sc, in);                         /*    0, or the first wrong line's number */
    fclose(in);
    if (wrong != 0) {                                           /*    slide 31: report the line, stop */
        fprintf(stderr, "%s: line %d is wrong\n", argv[1], wrong);
        return 1;
    }

    int rc;                                                     /* set by every iom361 call */
    uint32_t *base = iom361_initialize(NUM_SWITCHES, NUM_LEDS, &rc);   /* 3. the hardware */
    if (base == NULL) {
        fprintf(stderr, "iom361_initialize failed: %d\n", rc);
        return 1;
    }
    iom361_set_display(false);                                  /*    the LED writes would print between trace lines */

    store_t *store = store_create();                            /*    every record of the run */
    if (store == NULL) {                                        /*    nothing has run yet: stop */
        fprintf(stderr, "out of memory for the store\n");
        return 1;
    }
    aux_t *history = aux_create(0);                             /*    the history notes; 0: no limit */
    if (history == NULL) {                                      /*    nothing has run yet: stop */
        fprintf(stderr, "out of memory for the history\n");
        store_destroy(store);
        return 1;
    }
    fsm_timers_t timers;                                        /*    the event code's memory (SPEC.md) */
    fsm_timers_init(&timers, sc.start);
    state_t state = CLOSED;                                     /*    the initial state */
    int store_full = 0;                                         /*    warn only once */
    int overwriting = 0;                                        /*    warn only once */
    int last = scenario_last_tick(&sc);                         /* 4. -1 with no data lines: no ticks */

    for (int tick = 0; tick <= last; tick++) {
        scenario_line_t line;                                   /* a. the world, from the line in force */
        scenario_at(&sc, tick, &line);
        _iom361_set_sensor1(line.temp_c, line.rh_pct);          /*    only main sets the world */
        _iom361_set_switches(line.switches);

        time_t now = sc.start + tick;                           /* b. the clock: one second per tick */

        reading_t reading;                                      /* c. the sensor, through the registers */
        rc = sensor_read(base, now, &reading);
        if (rc != 0) {                                          /*    a failed read stops the run */
            fprintf(stderr, "tick %d: sensor_read failed: %d\n", tick, rc);
            store_destroy(store);
            aux_destroy(history);
            return 1;
        }
        uint32_t switches = iom361_readReg(base, SWITCHES_REG, &rc);   /* d. the switch, through the register */

        action_t action;                                        /* e. the state machine: event, step, timers */
        int event;                                              /*    the cause, or -1 */
        state = fsm_tick(&timers, state, &reading, switches, &event, &action);
        if (action != A_NONE && action != A_UNDEFINED) {        /*    a vent movement or storm event: note it */
            aux_note_t note = { .when = now, .action = action, .cause = (event_t)event, .next = state };
            if (aux_push(history, &note) == 1 && !overwriting) {   /* no room: the oldest note went */
                fprintf(stderr, "tick %d: out of memory; the oldest history notes are being overwritten\n", tick);
                overwriting = 1;
            }
        }

        uint32_t leds = fsm_leds(state);                        /* f. the outputs, from the state */
        iom361_writeReg(base, LEDS_REG, leds, &rc);             /*    both LEDs belong to the vent: a plain write */
        rgb_t color = fsm_rgb[state];
        iom361_writeReg(base, RGB_LED_REG, build_rgb_reg(1, color.red, color.green, color.blue), &rc);

        uint32_t status = status_pack(state, leds & LED_MOTOR_OPEN, leds & LED_MOTOR_CLOSE,
                                      switches & 0x1u);         /* g. the status word: state, motors, wind */
        record_t record = { .reading = reading, .state = state, .status = status };
        if (store_insert(store, &record) != 0 && !store_full) { /* h. the store: -1 only if memory runs out */
            fprintf(stderr, "tick %d: out of memory; later records are not kept\n", tick);
            store_full = 1;
        }

        char when[32];                                          /* i. one trace line, the time in UTC */
        scenario_time(now, when, sizeof when);
        printf("%s state=%s temp=%.1f rh=%.1f leds=0x%x status=0x%08x\n",
               when, state_name(state), reading.temp_c, reading.rh_pct, leds, status);
    }

    print_history(history);                                     /* 5. the last 5 notes */
    store_destroy(store);                                       /* 6. done */
    aux_destroy(history);
    return 0;
}

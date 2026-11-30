# ECE 361 repository - C11 only. Build with make: gcc -std=c11 -Wall -Wextra, no warnings. - Every homework lives in its own folder (hw01/ ... hw09/), the project in project/. - Run make test after every change and show me the result. - Explain every change you make. Keep functions small. - Never commit or push. I do that myself after reading the diff. Docs contains context for the homework and project requirements that inform how the homework is built.


## How the pieces connect

Status: hw01–hw09 finished. project/ is done through step 19 (week 8); see
project/PROGRESS.md for the step table. Next: the week 9 report. Freeze:
Sun Dec 6, 11:59pm.

### Rule: project/ is self-contained
- No folder includes from another folder (no `../` in any #include or Makefile).
- Code moves from a homework into project/ by copying the file. A fix to a
  copied file must be made in both places, then `make test` in both folders.

### Files copied into project/
| project/ file          | Source | State of the copy                         |
| ---------------------- | ------ | ----------------------------------------- |
| bits.[ch]              | hw01/  | identical                                 |
| sensor.c               | hw06/  | identical                                 |
| sensor.h               | hw06/  | same declarations, comments rewritten     |
| scenario.[ch] (+clock) | hw06/  | identical                                 |
| iom361_r4.[ch]         | given  | identical in hw06/ and project/, never edit |

Not copied: hw06/panel.[ch]. The project drives the LEDs from fsm_leds()
and fsm_rgb() in main.c instead.

### Patterns the project reuses (rewritten, not copied)
| project/ code                         | Modeled on                              |
| ------------------------------------- | --------------------------------------- |
| fsm.[ch]: table, fsm_step, *_name     | hw05/lock.[ch]                          |
| fsm.c: status_pack / status_unpack    | hw01/status.[ch], using get/set_field   |
| store.[ch]: opaque type               | hw04/tally.[ch]                         |
| store.c: the tree (insert, destroy)   | hw08/bst.c, one node per key + a list   |
| aux.[ch]: the history stack           | hw07/istack.[ch], overwrites when full  |
| sensor.c: write *r only on success    | hw03/ptr.c minmax                       |
| scenario.c: blank and comment lines   | hw02/reading.c                          |
| main.c: the replay loop               | hw06/main.c                             |
| regress.sh + scenarios/ + expected/   | hw02/regress.sh, hw06/regress.sh        |
| tests/check.[ch]: check(cond, name)   | hw05/tests/test_lock.c                  |
| fsm table checker (optional test)     | hw05/check.[ch] fsm_check               |

### Includes inside project/
- main.c    -> iom361_r4.h, sensor.h, scenario.h, fsm.h, store.h, aux.h
- fsm.h     -> sensor.h (reading_t);  fsm.c -> bits.h
- store.h   -> sensor.h (reading_t), fsm.h (state_t)
- sensor.c  -> iom361_r4.h
- scenario.[ch], bits.[ch] -> nothing else in the project
- aux.h     -> fsm.h (action_t, event_t, state_t)
- report.[ch] -> empty stub, already in the Makefile's OBJS
- Adding or removing an #include means updating that .o line in the Makefile.

### Same name, different thing
- state_t, event_t, action_t, transition_t, state_name: hw05/lock.h (the lock)
  and project/fsm.h (the vent). Never mix the two headers.
- status_t / status_unpack: hw01 takes a uint16_t thermostat word,
  project takes a uint32_t vent status word.
- check.h: hw05/check.h declares fsm_check; project/tests/check.h declares
  the check() test helper.
- reading: hw02/reading.h is a file reader returning arrays; reading_t in
  sensor.h is one timestamped sample.
- hw02/readings.c is the original one-file starter, kept for reference.
- stack: hw07/istack holds ints; project/aux holds aux_note_t history notes,
  and overwrites its oldest note when it cannot grow (istack returns -1).
- tree: hw08/bst holds int keys; project/store's tree will hold record_t.
- ht_t (hw09) is the hash table; nothing in project/ uses it.

### Not built yet in project/
- Week 9: report.[ch] and --report, scenario 6. HW9's hash table is not
  used: its "S4: aux.c becomes this table" is for S4 projects; this one is S1.
- Week 10: the rest of SPEC.md
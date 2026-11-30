# Project 18: Greenhouse vent

*Drafted by Claude at the user's request, from the planning notes the user
and Claude worked through in `MODULES.md`. The device itself is specified in
[SPEC.md](SPEC.md); this file records how the program is put together, where
each part comes from, and who decided what. Progress, module by module, is in
[PROGRESS.md](PROGRESS.md).*

## Overview

*Written by Claude at the user's request (2026-11-29), as a catch-up before
weeks 7 and 8. It builds in three layers: what the project is, how far it
has come, and the decisions still coming, with the reasons behind them.*

### Layer 1: what the project is

**The device.** A greenhouse has a vent in its roof that a motor opens and
closes. The program is the small computer that decides when to move it:

- too **hot or humid**: the vent opens to let air out;
- **cool and dry** again: it closes;
- the **wind alarm** goes off: the vent shuts and **locks**, so a storm
  cannot tear it off, and stays locked until the wind has been calm for 2
  minutes (120 ticks).

**The hardware is a model.** There is no real vent or sensor. The iom361
library imitates a board with a temperature and humidity sensor, a switch
(the wind alarm) and lights, and the program reads and writes it the way it
would a real board.

**The weather is a script.** A scenario file describes a day ("at second 0
it is 26 °C, at second 5 the wind alarm turns on, ..."). The program plays
it back one second (one *tick*) at a time and prints one line per second:
the time, what the vent is doing, the temperature and humidity, and which
lights are on. The tests compare those lines with lines worked out by hand.

**Given by the project sheet:** the five things the vent can be doing
(`CLOSED`, `OPENING`, `OPEN`, `CLOSING`, `STORM_LOCK`) and three rules:

1. Open at 28 °C or 85 %RH. Close at 24 °C, but only if the humidity is also
   down to 75 %RH.
2. Opening or closing takes 20 seconds.
3. The wind alarm closes the vent from any state; the lock lasts until the
   alarm has been off for 120 seconds.

**Decided for the project:** everything the rules do not say. These are the
situations a real greenhouse runs into. "Settled" means a rule already
decides it; the full list, with the user's words, is under
[Decisions](#decisions).

| Real-world situation | What the vent does | Who decided |
| --- | --- | --- |
| hot **and** windy at the same time | wind wins: a vent that opens in a storm gets damaged | settled by rule 3 |
| a storm starts while the vent is opening or open | it closes over the full 20 seconds, then locks; it never jumps to "locked" while still open | the user: going straight to `STORM_LOCK` "breaks rule 2" |
| it cools down while the vent is still opening | it finishes opening, then closes; the motor never reverses halfway | the user |
| it heats up while the vent is closing | it finishes closing, then opens again | the user |
| cold but very humid (15 °C, 90 %RH) | it opens: rule 1 says "or 85 %", with no temperature exception | settled by rule 1 |
| between 24 and 28 °C | nothing changes; this gap (hysteresis) keeps the motor from going back and forth | settled by rule 1 |
| a short gust that ends while the vent is still closing | remembered: the vent still locks when shut, so a hot greenhouse cannot open it again at once | settled by rule 3 |
| the alarm flickers off and on within the 2 minutes | the 2-minute count starts over | settled by rule 3 |
| several things happen in one second | one at a time, by priority: the motor finishing, then wind, then climate | the user (one at a time); the order is settled, since any other order breaks a rule |
| does "too hot" count every second, or only the moment it becomes true? | every second, so nothing is lost: counted only on the change, a vent unlocked during a heat wave would never open | settled, and the user: "we dont want to lose information" |

### Layer 2: progress, in plain terms

The program has six parts, each with one job:

| Part | Its job, in plain terms | Status |
| --- | --- | --- |
| **The thermometer reader** (`sensor`) | reads the sensor and turns raw numbers into "26.0 °C, 70.0 %" | done |
| **The brain** (`fsm`) | from what the vent is doing and what is happening now, decides what it does next, with a lookup table instead of a tangle of `if`s | done |
| **The filing cabinet** (`store`) | keeps a record of every second (reading, vent state, a compact status code), filed by temperature | done (week 8): a tree with one node per 0.5 °C step and no fixed limit |
| **The logbook** (`aux`) | notes like "at 08:03 the vent started closing, because of wind", newest on top; the last 5 are printed at the end | done (week 7); day-script 2 still to come |
| **The summary writer** (`report`) | at the end, the 5 hottest moments: when, and whether the vent was open | not started (week 9) |
| **The player** (`main`, `scenario`) | reads the weather script, runs the clock, feeds the other parts, prints one line per second | done, except the summary hook |

Six of the seven required day-scripts exist: a normal warm-then-cool day
(1), the logbook growing past 8 notes (2), every threshold hit exactly (3), a storm that comes and goes (4), the
switch flipped in every state (5), and a day that crosses midnight (7).
Still to come: the summary (6).

**What is left:**

1. The summary (week 9), day-script 6, and `--report`.
2. The written answers in `SPEC.md`: the state drawing, the 2038 question,
   and two short essays.

### Layer 3: the decisions for weeks 7 and 8, and why

Each one is marked **settled** (the sheet already answers it), **decided**
(a choice that has been made, with the reason), or **open**.

#### The logbook (`aux`)

**What one note holds. Decided by the user.** The time, the **action** (what
happened: start opening, start closing, stop, storm, storm clear), the
**cause** (why: the event, such as wind or cool-and-dry) and the **next
state**. Newest on top.
*Why it matters:* "started closing" alone does not say why. At 08:03 the vent
may close because it cooled down or because a storm hit, and those mean very
different things to a grower. The state machine already reports the event
every tick, so keeping it costs nothing. In the code, "event" already means
the cause, so the field is called `cause`, not `event`.

**Which seconds get a note. Settled, confirmed by the user.** The sheet says
"every vent movement and storm event": every action except "nothing". "Stop"
(the motor finishing) is included, so the log shows when a movement began
and when it ended. Seconds where nothing happens get no note.

**A note when a movement holds off a change. Decided by the user: no.** The
only real interruption, a storm while opening, already shows in the log: the
note says "start closing" with the cause "wind". A climate change during a
movement (it cools while opening) is held off until the movement ends, and
leaves no note. Logging it would need a new action in four cells of the
state machine's table and a way to write it only once, because events repeat
every second while their condition holds. The user: "maybe its too much
extra and unnecessary".

**How it grows. Settled.** Room for 8 notes at first, doubling when full (8,
16, 32, ...). Growing by a fixed 8 each time would copy the whole log again
and again as it gets long. Doubling copies rarely, so on average each note
costs about the same however long the day is.

**When there is no memory for a new note. Decided by the user: overwrite the
oldest notes, and warn.** The user: "a sensible solution and a common one for
this type of data". It also never loses anything that is printed: `main`
prints only the newest 5, and overwriting only ever loses the oldest. On a
real device, failing to write a log entry should not stop the vent from
closing in a storm: controlling the vent is the safety job, the log is a
record. The program warns on `stderr` the first time it happens (so the trace
is not changed) and adds a line after the last 5 events.
*Testing it:* a failing `realloc` cannot be made to happen on purpose, so
`aux_create` takes a maximum size. `main` passes 0 (no limit); the tests pass
a small number, and the overwrite happens for real.

**The printout of the last 5. Decided:** the layout Claude proposed, approved
by the user, shown under [How to build and test](#how-to-build-and-test).
It goes to standard output after the trace, so every expected trace gained
these lines.

#### The filing cabinet (`store`, as a tree)

**Records that share a key. Decided by the user: option A, a list in each
node.** Records are filed by temperature in half-degree steps, so 25.1 and
25.3 °C share a key. In a real greenhouse the temperature sits still for
long stretches: an hour at 25 °C is 3600 records with one key. The two
options, and what each does with that hour:

| | **B: a tie-break on time** (HW8 as written: equal keys go right) | **A: a list in each node** |
| --- | --- | --- |
| an hour at a steady 25 °C | each new record goes right of the last: a chain 3600 tall | 1 node, holding 3600 records in a list |
| the tallest the tree can get | the number of **records**, with no limit | the number of **0.5 °C steps**: at most about 400 |
| inserting that hour | walks the whole chain each time, about 6.5 million steps | one trip down a short tree, then onto the end of a list |
| a recursive walk or destroy | thousands of calls deep, a crash risk on a small device | at most about 400 deep |
| find by key | keeps searching the right side after a match | one node; its list is the answer |
| extra code | none beyond HW8 | a list head and tail in each node; destroy frees each list, then the node |

This is HW8's lesson about sorted input (height equals count), and the
sheet hints at it: "duplicate keys are common". The user: "if there is any
more problems with option B than A we should consider refactoring the code
to allow option A". B had every problem but the amount of code. Either way
`store.h` stays the same, so the change stays inside `store.c`.

**The 5000-record limit. Decided by the user: removed, with `malloc` "as in
the homework".** From HW7: check every `malloc`, free the first block if the
second fails, and return -1 with nothing changed. From HW8: allocate the new
node **before** touching the tree, and walk down with loops. `STORE_MAX` and
`STORE_POOL` have left `store.h`.

**When the store runs out of memory. Decided: warn and stop storing, no
overwriting.** Claude's proposal; the user first suggested overwriting, as in
the logbook, then agreed. The reasons:

1. The two keep different things. The logbook answers "what happened
   recently?", and only its newest 5 are printed. The store answers "what
   happened over the whole run?", and its reader, the report, wants the
   hottest moments of the whole run, which may well be in the morning.
   Overwriting the oldest would quietly turn the report into "the hottest of
   the last few hours".
2. Stopping is visible. The warning names the tick where storing stopped, so
   the report is known to cover ticks 0 to that one. Overwriting slides the
   window forward with no record of where it starts.
3. In the stack the oldest note is always at the bottom. In the tree records
   are sorted by temperature, so the oldest could be anywhere. Overwriting it
   would need a second structure to find it and a delete for the tree, which
   the sheet does not ask for, and that is the hardest operation on a tree.
4. Real devices differ the same way: a dashcam or a system log overwrites; a
   data logger that summarizes a period reports "memory full at 14:02"
   rather than drop the morning without saying so.

**What height means. Settled by HW8's habit:** empty is 0, one node is 1. With
option A it counts temperature steps, not records: 100 records at one
temperature give height 1. The tests have to be written with that in mind.

#### The summary (`report`, week 9: not started)

These are noted now so they are not forgotten:

- **Rank by exact temperature, not by key. Settled, but a trap.** "The 5
  highest temperatures" means 30.4 beats 30.1, even though they share a key.
  Inside a key the tree keeps records in time order, so "the last 5 records
  in the tree" would be wrong. The report has to look at every record and
  keep its own top 5, sorted by temperature and then by the earlier tick.
- **Repeated readings. Settled.** At a steady 31.0 °C for 10 minutes, the top
  5 are five lines of 31.0 at five seconds in a row: "ties are broken by the
  earlier tick" means exactly that.
- **What "the vent was open" means. Open:** only `OPEN`, or anything not
  shut (`OPENING`, `OPEN`, `CLOSING`). A half-open vent already lets air
  through, so the choice changes what "33 °C, vent not open" tells a grower.
- **The format and the "nothing to report" message. Open.**

## How to build and test

Run these from `project/`:

```bash
make            # builds vent with gcc -std=c11 -Wall -Wextra -g
make test       # the unit tests (with the sanitizers), then every scenario
make clean      # removes everything make built
./vent scenarios/NAME.txt   # replays a scenario: one trace line per tick
```

A trace line looks like the sheet's example:
`2026-10-06 08:00:46 state=OPENING temp=26.0 rh=70.0 leds=0x1 status=0x00000011`.
After the last tick, a blank line and the last 5 history notes, newest first
(the layout Claude proposed and the user approved):

```
last 4 events, newest first:
2026-10-06 08:01:00 action=STOP cause=MOTOR_CLOSE_20 next=CLOSED
2026-10-06 08:00:40 action=START_CLOSE cause=COOL_DRY next=CLOSING
2026-10-06 08:00:25 action=STOP cause=MOTOR_OPEN_20 next=OPEN
2026-10-06 08:00:05 action=START_OPEN cause=COOL_ENABLE next=OPENING
```

With fewer than 5 notes the heading says how many; with none it prints
`no events`. If notes were overwritten, `(older events were overwritten)`
follows, and a warning went to `stderr` when it first happened.
`--report` is accepted but not written yet (week 9): it says so and exits 1.

*The test setup was written by Claude at the user's request.*

- `tests/test_all.c` runs every module's tests and prints one line at the
  end: the number passed and failed. It exits with 1 if any failed, so
  `make test` fails.
- Each module has its own test file, `tests/test_<module>.c`, with one
  function that `test_all.c` calls.
- `tests/check.c` holds the `check(cond, name)` helper from HW5's tests: it
  prints PASS or FAIL with the test's name.
- The tests are built straight from the sources with
  `-fsanitize=address,undefined`, as the sheet requires, so they never share
  an object file with `vent`.
- `regress.sh` runs the unit tests, then `./vent` on every scenario in
  `scenarios/`, comparing each trace with the file of the same name in
  `expected/` (as in HW2 and HW6). It ends with the one line the sheet asks
  for: the number passed and failed, unit tests and scenarios together.

### The scenarios

*Written by Claude. Each expected trace was checked against states worked
out by hand from the rules before it was saved.*

| Scenario           | The sheet's | What it shows                                                                                                                                      |
| ------------------ | ----------- | -------------------------------------------------------------------------------------------------------------------------------------------------- |
| `1_normal.txt`     | 1           | warms to 28.0 C and opens (OPEN 20 ticks later), cools to 24.0 C and closes                                                                        |
| `2_growth.txt`     | 2           | two open-and-close cycles (heat, then humidity) and a third opening: 10 history notes, so the stack doubles from 8 to 16 on the 9th; the last 5 printed are notes 10 to 6 |
| `3_thresholds.txt` | 3           | each threshold at exactly its value triggers; 27.9 C, 24.1 C, 75.1 %RH and 84.9 %RH do not                                                         |
| `4_storm.txt`      | 4           | a storm closes the open vent and locks it; the alarm comes back within 120 ticks, so the count starts over; the lock ends and the vent opens again |
| `5_unexpected.txt` | 5           | the switch changes in every state, including a gust that ends before the storm closing is done (the vent still locks)                              |
| `7_midnight.txt`   | 7           | starts at 23:59:40; the date changes at tick 20 while the vent is opening                                                                          |

Scenario 6 (the report, week 9) comes later. Scenario 2 uses only the
existing kinds of notes: the user chose that over adding progress notes
during a movement, which would have pushed the real events out of the
last-5 printout.

## How the program fits together

Once per tick, `main` runs this loop (from the project sheet, "main.c: the
program"):

```
           ┌────────────── main.c (scenario replay, clock, trace) ──────────────┐
           │                                                                    │
 scenario ─┼─► _iom361_set_sensor1 / _set_switches   (the "world", main only)   │
  line     │                                                                    │
           │   sensor_read(base, now, &reading) ──► reading_t {t, temp_c, rh}   │
           │                     │                                              │
           │   read SWITCHES_REG ┤                                              │
           │                     ▼                                              │
           │   event code: reading + switches + timers ──► one event, or -1     │
           │                     ▼                                              │
           │   fsm_step(state, event, &action) ──► next state + action          │
           │                     ▼                                              │
           │   write LEDS_REG and RGB_LED_REG from the state                    │
           │   status word = pack(state, motor bits, wind bit)                  │
           │   store_insert(store, record_t {reading, state, status})           │
           │   a movement or storm: aux_push a note (time, action, cause, state)│
           │   print one trace line                                             │
           └────────────────────────────────────────────────────────────────────┘
 after the run: the last 5 notes from the stack (the report: week 9)
```

Only `main.c` and the tests call `_iom361_set_sensor1` and
`_iom361_set_switches`. `sensor.c` and `fsm.c` never do: on a real board
those functions would not exist.

### The modules, and the homework each one is built from

| Group       | Files                                                         | Job                                   | Built from                                     |
| ----------- | ------------------------------------------------------------- | ------------------------------------- | ---------------------------------------------- |
| **Measure** | `sensor.[ch]`, `iom361_r4.[ch]`                               | registers → `reading_t`               | HW6 Part 1 (`sensor_read`), HW3 contracts      |
| **Decide**  | `fsm.[ch]`                                                    | events → next state and action        | HW5 lock                                       |
| **Record**  | `store.[ch]`, `bits.[ch]`, the status word                    | keep every `record_t`, ordered by key | HW4 tally, HW1 `get_field`/`set_field`         |
| **History** | `aux.[ch]`                                                    | stack of vent events, newest on top   | HW7                                            |
| **Report**  | `report.[ch]`                                                 | top 5 temperatures (week 9)           | HW2 stats, HW3 `minmax`                        |
| **Program** | `main.c`, `scenario.[ch]`, `Makefile`, `tests/`, `scenarios/` | replay, clock, trace, tests           | HW6 Part 3 and 4, HW2 `regress.sh`, HW5 `main` |

The pieces each module reuses:

- **`bits.[ch]`** is copied unchanged from HW1:
  [hw01/bits.c:22-48](../hw01/bits.c#L22-L48). The status word is packed with
  `set_field` and unpacked with `get_field`. `set_field` returns 0 for a bad
  position or width ([hw01/bits.c:41-43](../hw01/bits.c#L41-L43)), which
  would erase the whole word, so the positions are constants, checked by the
  pack/unpack test.
- **The status word** follows HW1's status module: one `#define` per position
  and width ([hw01/status.h:5-15](../hw01/status.h#L5-L15)), and one
  `get_field` per field on unpack ([hw01/status.c:7-24](../hw01/status.c#L7-L24)).
  It differs in two ways: the word is `uint32_t`, not `uint16_t`, and there is
  also a pack function. HW1's `mode_invalid` check
  ([hw01/status.c:18-22](../hw01/status.c#L18-L22)) is the model for flagging
  a state value above 4.
- **`sensor_read`** follows the HW3 contract pattern of `minmax`
  ([hw03/ptr.h:14-26](../hw03/ptr.h#L14-L26)): check the arguments first,
  write the outputs only at the end, and leave them unchanged on failure
  ([hw03/ptr.c:23-40](../hw03/ptr.c#L23-L40)). The header comments use HW3's
  `Takes / Returns / Assumes` style.
- **The store** is an opaque type like HW4's tally:
  `typedef struct store store_t;` as in [hw04/tally.h:10](../hw04/tally.h#L10),
  with the inside written only in `store.c`, as in
  [hw04/tally.c:22-27](../hw04/tally.c#L22-L27). The sorted insert is
  `tally_add`'s: find the spot with a compare, shift the rest up one, write
  ([hw04/tally.c:68-96](../hw04/tally.c#L68-L96)). `record_compare` takes the
  place of `strcmp`. A new record goes **after** the records with an equal
  key, so equal keys stay in tick order. The `NULL` handling of tally's
  contracts ([hw04/tally.h:22-56](../hw04/tally.h#L22-L56)) is the model for
  the store's. `store.h` must not mention an index or an array, so that the
  tree in week 8 changes nothing outside `store.c`.
- **The tree** (week 8) replaced the sorted array inside `store.c`, and
  nothing outside it changed except `store.h`'s comments and its two size
  `#define`s, and `main`'s warning text. *Written by Claude at the user's
  request, from a plan the user approved.* Insert is HW8's `bst_insert`
  ([hw08/bst.c](../hw08/bst.c)): the record is allocated first, then a
  `current`/`parent` loop walks down; a new key gets a node, and if that
  `malloc` fails the record's block is given back (HW7's rule), so nothing
  changes. Find is `bst_contains`'s loop. Destroy is HW8's rotate-and-free
  loop, freeing each node's list first. The walk and the height are
  recursive, through two small `static` helpers (`walk_node`,
  `node_height`) that take a node: HW8 used no helpers and the wrapper trick
  instead, which does not fit a `struct store` that also holds `count`.
- **The history stack** (`aux.[ch]`) is HW7's `istack`
  ([hw07/istack.c](../hw07/istack.c)) holding `aux_note_t` notes (time,
  action, cause, next state) instead of ints: the same two `malloc`s in
  create, `realloc` into a second pointer in `grow`, and pop and peek that
  leave `*note` alone on failure. *Written by Claude at the user's request.*
  It differs in one way, the user's choice: when it cannot grow, it
  overwrites the oldest note instead of returning -1. Until then `notes[0]`
  is the bottom, as in istack; after the first overwrite the array is used
  as a circle, the bottom moving up one slot per overwrite, and it never
  grows again (a `realloc` would break the circle's order). `aux_create`
  takes a maximum so that the tests can make the overwrite happen.
- **The state machine** has the shape of HW5's lock: the enums with an `N_`
  count last and `A_UNDEFINED = 0` ([hw05/lock.h:4-7](../hw05/lock.h#L4-L7)),
  a table with designated initializers ([hw05/lock.c:24-49](../hw05/lock.c#L24-L49)),
  a step function that only looks up the table
  ([hw05/lock.c:52-56](../hw05/lock.c#L52-L56)), and name functions for the
  trace ([hw05/lock.c:79-85](../hw05/lock.c#L79-L85)). The HW5 bonus checker
  ([hw05/check.c:140-148](../hw05/check.c#L140-L148)) works on any table of
  `transition_t`, so it can check the vent table for left-out cells and states
  with no way out.
- **The tests** follow [hw05/tests/test_lock.c](../hw05/tests/test_lock.c):
  every cell against a second copy of the table written in the test
  ([test_lock.c:49-91](../hw05/tests/test_lock.c#L49-L91)), and short
  sequences through a `run` helper
  ([test_lock.c:154-166](../hw05/tests/test_lock.c#L154-L166)).
- **A test program cannot link `main.o`**, because both have a `main()`
  ([hw05/Makefile:26-27](../hw05/Makefile#L26-L27) links tests from other
  `.o` files). So anything that needs a unit test lives outside `main.c`.

## Decisions

Who decided each item, and the reason given. "Settled" means the project
sheet, a handout, a lecture slide or C itself determines the answer. Reasons
in quotes are the user's own words.

| Decision                                                         | Choice                                                                                                               | Who                                       | Reason given                                                                                                                                                                                                          |
| ---------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------- | ----------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Status word layout                                               | flags at bits 0–2, state at bits 4–6 ("layout C")                                                                    | the user                                  | "it matches our current available code base and will easily plug into the project repo"                                                                                                                               |
| Where the status word lives                                      | `fsm.c`, with the state machine                                                                                      | the user, with Claude agreeing            | the user thought it "makes the most sense"; Claude: the store only holds what it is given, the way it holds the reading and the state, and the state machine is what knows the state and the motor                    |
| Where the event code lives                                       | `fsm.c`, with the status word and the timers                                                                         | the user                                  | "keep them together ... as they have accompanying functionality", and "to keep main tidy"                                                                                                                             |
| Where the motor timer lives                                      | with the state machine, "for now at least"                                                                           | the user                                  | none given                                                                                                                                                                                                            |
| `sensor_read`'s prototype and `reading_t`                        | as in the HW6 handout                                                                                                | settled                                   | HW6 Part 1 gives them                                                                                                                                                                                                 |
| `sensor_read` return value                                       | 0, or the iom361 `rc`; `*r` unchanged on failure                                                                     | settled                                   | HW6 Part 1                                                                                                                                                                                                            |
| `sensor_read` with a `NULL` `r`                                  | not allowed: the contract says `r` must not be `NULL`                                                                | the user                                  | none given                                                                                                                                                                                                            |
| A raw-to-tenths helper next to `sensor_read`                     | no: `sensor_read` only                                                                                               | the user                                  | "do it like the homework"                                                                                                                                                                                             |
| Rounding to 0.1                                                  | integers only, from the raw value                                                                                    | the user                                  | none given                                                                                                                                                                                                            |
| The `(int)(x + 0.5)` cast                                        | not used                                                                                                             | settled                                   | rounds negatives wrong; week 6 slide 8                                                                                                                                                                                |
| Store key                                                        | `floorf(temp_c * 2)`: a boundary value starts the step above                                                         | the user                                  | "we round up like in scientific notation"                                                                                                                                                                             |
| `roundf` or `(int)` for the key                                  | not used                                                                                                             | settled                                   | `roundf` breaks the sheet's example (21.2 and 21.4 must share a key); `(int)` makes the step around 0 °C 1.0 °C wide                                                                                                  |
| Duplicate keys | every record kept, equal keys in tick order. In the tree (week 8): option A, one node per key, holding a list of its records in tick order | the user, from Claude's comparison of the two options | "if there is any more problems with option B than A we should consider refactoring the code to allow option A". B (a tie-break on time) makes a steady temperature a chain as tall as the number of records; A keeps the height at most the number of 0.5 C steps |
| Fixed size or `malloc` for the store | fixed size until week 8; then `malloc`, with no limit, in the way of HW7 and HW8 | the user | first: `malloc` had not been covered; then: "see homework for details on how i would like that implemented" |
| `store_height` before the tree                                   | returns −1; height tests in week 8                                                                                   | the user                                  | none given                                                                                                                                                                                                            |
| Closing event                                                    | one combined "cool and dry" event                                                                                    | settled                                   | one lookup sees one event, and the given states cannot remember half a condition                                                                                                                                      |
| Opening events                                                   | two, one per cause                                                                                                   | the user                                  | "for easier debugging"                                                                                                                                                                                                |
| Motor events                                                     | two, one per direction                                                                                               | the user                                  | "we need to be more explicit"                                                                                                                                                                                         |
| Wind events                                                      | `WIND_ALARM_ON` and `WIND_ALARM_OFF_120`, with the 120 ticks counted outside the table                               | the user                                  | agreed ("sounds good")                                                                                                                                                                                                |
| LEDs                                                             | set from the state                                                                                                   | the user                                  | none given                                                                                                                                                                                                            |
| Several conditions in one tick                                   | one event per tick, by priority                                                                                      | the user                                  | none given                                                                                                                                                                                                            |
| Priority order                                                   | motor events, then wind, then climate                                                                                | settled                                   | with wind before the motor, a storm-closing vent never sees the motor finish and never locks; wind before climate, by rule 3                                                                                          |
| A gust that ends during closing                                  | remembered until `STORM_LOCK`                                                                                        | settled                                   | rule 3; otherwise the vent ends `CLOSED`, never locked                                                                                                                                                                |
| Every tick or only on a change                                   | every tick (level), timers included                                                                                  | settled, and the user's choice            | rule 1 and the sheet's "level" switch; the user: "we dont want to lose information"                                                                                                                                   |
| Ticks with no event                                              | −1, and no step                                                                                                      | the user                                  | "like homework 5"                                                                                                                                                                                                     |
| The 20 ticks                                                     | `now - motor_start >= 20`                                                                                            | settled                                   | rule 2, and "durations are differences between timestamps"                                                                                                                                                            |
| Cold and humid                                                   | opens at ≥ 85 %RH at any temperature                                                                                 | settled                                   | both halves of rule 1; the user: "use the design choice that does not violate rules"                                                                                                                                  |
| Wind while opening or open                                       | to `CLOSING`, then `STORM_LOCK` when shut                                                                            | the user                                  | "closing takes 20 ticks, we dont go straight to storm_lock as that breaks rule 2"                                                                                                                                     |
| Wind while closing                                               | keep closing, lock when shut                                                                                         | the user                                  | follows from the previous row ("ok")                                                                                                                                                                                  |
| Alarm off and on within 120 ticks                                | the count starts over                                                                                                | settled                                   | rule 3, "has been off for 120 ticks"                                                                                                                                                                                  |
| Leaving `STORM_LOCK`                                             | to `CLOSED`                                                                                                          | settled                                   | the vent is shut and no longer locked                                                                                                                                                                                 |
| Wind while `CLOSED`                                              | to `STORM_LOCK`                                                                                                      | settled                                   | rule 3, "from any state"                                                                                                                                                                                              |
| Climate changes while `OPENING` or `CLOSING` (silent rules 1, 2) | finish the movement, then move back                                                                                  | the user                                  | none given                                                                                                                                                                                                            |
| RGB colors                                                       | `CLOSED` green, `OPENING` orange, `OPEN` red, `CLOSING` yellow; `STORM_LOCK` blue (0, 0, 255), replacing a black placeholder | the user                                  | none given for the first four; the 0–255 values are Claude's proposal. Blue, not black: black looks the same as an LED that is off, and the storm lock most needs to be seen                                                                                                                                                                    |
| How find by key returns several records                          | a callback called once per match, like the in-order walk                                                             | the user                                  | none given                                                                                                                                                                                                            |
| The store's maximum | 5000 records until week 8; then none. An insert that runs out of memory returns an error, and `main` warns once and goes on: the store does not overwrite | Claude's proposal, accepted by the user | "we'll fix it later. no malloc yet"; for no overwrite, the user: "you are right". The report covers the whole run, the oldest record can be anywhere in the tree, and the tree has no delete |
| Where the clock function lives                                   | `scenario.c`                                                                                                         | the user                                  | none given                                                                                                                                                                                                            |
| Event and action names                                           | `COOL_DRY`, `MOTOR_OPEN_20`, `MOTOR_CLOSE_20`; `A_START_OPEN`, `A_START_CLOSE`, `A_STOP`, `A_STORM`, `A_STORM_CLEAR` | proposed by Claude, approved by the user  | none given                                                                                                                                                                                                            |
| The timers and the storm memory                                  | a struct passed by pointer                                                                                           | the user                                  | none given                                                                                                                                                                                                            |
| Comparing with the thresholds                                    | whole tenths, as integers                                                                                            | the user                                  | none given                                                                                                                                                                                                            |
| Order of the work                                                | project steps 1–9 first; then HW6; then HW6's sensor, scenario and loop are copied into the project                  | the user                                  | steps 1–9 do not need HW6                                                                                                                                                                                             |
| One test program for all modules                                 | `tests/test_all.c` calls one function per module file                                                                | Claude                                    | the sheet asks `make test` to end with one passed/failed line                                                                                                                                                         |
| Flags in `status_pack`                                           | any nonzero value packs as 1                                                                                         | Claude                                    | `set_field` cuts a value to its field, so 2 would pack as 0                                                                                                                                                           |
| `status_t`                                                       | a struct with one member per field, and `state_invalid` for a state field of 5 to 7                                  | Claude                                    | the shape of HW1's `status_t` and its `mode_invalid`                                                                                                                                                                  |
| The store's key                                                  | computed from `temp_c` each time, not stored in the record                                                           | Claude                                    | `record_t` keeps exactly the three fields the sheet lists                                                                                                                                                             |
| `store_key`                                                      | public in `store.h`, so a caller can turn a temperature into the key that `store_find` takes                         | Claude                                    | `store_find` takes a key, not a temperature                                                                                                                                                                           |
| `store_find`'s return value                                      | the number of matches; a `NULL` visit only counts                                                                    | Claude                                    | none beyond convenience for tests and the report                                                                                                                                                                      |
| Stores at once | a fixed pool of 4 (`STORE_POOL`) until week 8; then each `store_create` mallocs one | Claude | no `malloc` yet |
| One function per tick                                            | `fsm_tick`: alarm memory, event, step, then the motor timer                                                          | Claude                                    | the motor timer has to start on the tick of the step that changes the state; `fsm_step` stays the sheet's "state and event in, next state out"                                                                        |
| `fsm_step` with a value out of range                             | stays in the same state, with `A_UNDEFINED`                                                                          | Claude                                    | the table has no such cell, so reading it would go past the array                                                                                                                                                     |
| Both opening conditions at once                                  | `COOL_ENABLE` is passed on                                                                                           | Claude                                    | the two columns are the same, so only the name changes                                                                                                                                                                |
| Names in code                                                    | `E_` and `A_` prefixes, as in HW5; the trace prints the names without them                                           | Claude                                    | the HW5 convention                                                                                                                                                                                                    |
| `sensor.c`, `scenario.[ch]` and the loop                         | copied from `hw06/`                                                                                                  | the user's plan                           | the HW6 handout's "next step"                                                                                                                                                                                         |
| The LED and RGB mapping                                          | `fsm_leds` and the `fsm_rgb` table in `fsm.c`; `main` passes the colors to `build_rgb_reg`                           | Claude                                    | in `fsm.c` they can be unit-tested, and `fsm.c` still does not need iom361                                                                                                                                            |
| Writing the LEDs                                                 | a plain write of the whole `LEDS_REG`, not HW6's `panel_led`                                                         | Claude                                    | both LEDs belong to the vent and are set from the state every tick, so there are no other bits to keep                                                                                                                |
| A history note | the time, the action (what happened), the cause (the event: why), and the next state; newest on top | the user; the names `action` and `cause` proposed by Claude, approved by the user | the user's proposal: "[most recent, timestamp, event, why, next state]". In the code "event" already means the cause, so the field is `cause` |
| Which ticks get a history note | every tick whose action is not `A_NONE`: start open, start close, stop, storm, storm clear | settled, confirmed by the user | the sheet: "every vent movement and storm event" |
| A note when a movement holds off a climate change | none | the user | "maybe its too much extra and unnecessary" |
| The history when memory runs out | the oldest notes are overwritten; a warning on `stderr` the first time, and a line after the last 5 events | the user; the two warnings proposed by Claude, approved | "a sensible solution and a common one for this type of data. The program should warn that this is happening or has happened". `main` prints only the newest 5, so they are never lost |
| Loops or recursion in the tree | loops for insert and find (one path down); recursion for the walk and the height (both sides); HW8's rotate-and-free loop for destroy | Claude's recommendation, approved by the user | the walk as a loop needs its own stack, which needs memory that can fail; with option A recursion is at most about 400 deep; destroy reuses code the user already explains |
| Helper functions in `store.c` | `static` helpers allowed: `walk_node`, `node_height`, `free_list` | the user ("good idea") | recursion on nodes needs a function that takes a node; HW8 had none by the user's choice there |
| The 100-insert height test | three versions: one temperature (1), rising steps (100), the same steps middle first (7) | Claude, in the plan the user approved | shows option A, HW8's sorted-input lesson, and the best case side by side |
| How scenario 2 grows the stack | two open-and-close cycles and a third opening: 10 real notes; no new kinds of notes | the user ("option A it is") | Claude advised against progress notes every 5 ticks: they have no cause, are not events in the sheet's sense, and would fill the last-5 printout. "Storm event" keeps its meaning: the lock and the clear, not every change of the alarm |
| A cap on the history | `aux_create` takes a maximum; `main` passes 0 (no limit), the tests pass a small one | Claude, approved by the user | a failing `realloc` cannot be made to happen in a test, so the overwriting would never be tested |
| The wind bit of the status word                                  | the `WIND_ALARM` switch itself, not the remembered storm                                                             | Claude                                    | the sheet's field is "wind alarm"                                                                                                                                                                                     |
| A full store                                                     | `main` warns once on `stderr` and goes on; the trace is not affected                                                 | Claude                                    | the user: "we'll fix it later. no malloc yet"                                                                                                                                                                         |
| `sensor_read` failing in `vent`                                  | stop, as HW6's H4                                                                                                    | Claude, carried over from HW6             | the user chose it for HW6                                                                                                                                                                                             |

## Open questions

- The report (week 9): what "the vent was open" means, the format, and the
  "nothing to report" message.

What `SPEC.md` still needs is listed at its end ("Still to come").

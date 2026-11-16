# HW7: a stack of int, and a bracket checker

*Drafted by Claude at the user's request, for the user to rewrite.*

## How to build and test

Run these from `hw07/`:

```bash
make                    # builds balance with gcc -std=c11 -Wall -Wextra -g
make test               # the unit tests, then the regression test
make memcheck           # the same tests, rebuilt with -fsanitize=address,undefined
make clean              # removes everything make built
./balance < FILE        # checks the brackets in one file
```

- `make memcheck` runs `make clean`, then `make test` with the sanitizers,
  then `make clean` again, so that a later plain `make` does not reuse a
  sanitized build. If a test fails, the last clean does not run.
- It finds leaks on Linux only. On macOS: `leaks --atExit -- ./tests/test_istack`.

## The modules

| File                   | What it is                                    | Why it is its own file                                                              |
| ---------------------- | --------------------------------------------- | ----------------------------------------------------------------------------------- |
| `istack.h`             | the interface of the stack: nine functions    | callers see only this; `istack_t` is opaque, so they cannot touch the fields        |
| `istack.c`             | the stack: one struct and one array, on the heap | the only place that knows how the values are stored and the only one that calls `malloc`, `realloc` and `free` for the stack |
| `balance.c`            | the bracket checker, a `main` program         | a user of the stack, through `istack.h` only                                        |
| `tests/test_istack.c`  | the unit tests of the stack                   | tests the ADT without `balance`                                                     |
| `inputs/`, `expected/`, `regress.sh` | the regression test of `balance` | tests the whole program: its one line of output and its exit status                 |
| `Makefile`             | `make`, `make test`, `make memcheck`, `make clean` | written and kept by Claude, at the user's request                              |

## `istack.c`: the stack

Claude wrote `istack.c` from pseudocode the user approved. The user wrote the
prototypes in `istack.h`; Claude added the comments, the include guard and
the includes. The user chose the names `stack`, `value`, `values`,
`capacity` and `double_stack`.

### `struct istack`

- `values` points to the array on the heap. `values[0]` is the bottom.
- `count` is how many values are held. The top is `values[count - 1]`.
- `capacity` is how many values the array can hold right now.
- The struct is completed only in `istack.c`.
- A stack is two blocks on the heap: the struct and the array. The caller's
  pointer points to the struct, which never moves. Only the array is
  replaced when the stack grows, so the caller's pointer stays valid.

### `istack_create`

- **Role:** makes a new, empty stack.
- **Takes:** nothing.
- **Returns:** the stack, or NULL if memory runs out.
- **Assumes:** the caller gives it back with `istack_destroy`.
- **Logic:** two `malloc` calls: the struct, then the array of
  `ISTACK_START` (8) `int`. Then `count = 0` and `capacity = 8`.
- **Why:** if the second `malloc` fails, the struct is freed before
  returning NULL, so nothing leaks. `sizeof *stack` is the size of what
  `stack` points to.

### `istack_destroy`

- **Role:** frees the stack and everything it holds.
- **Takes:** a stack, or NULL.
- **Returns:** nothing. NULL does nothing.
- **Assumes:** the stack is not used again and is not destroyed twice.
- **Logic:** frees the array, then the struct.
- **Why:** in the other order, `stack->values` would be read from memory
  that was already freed.

### `grow`

- **Role:** doubles the room. `static`: private to `istack.c`, not in the header.
- **Takes:** a stack that is not NULL.
- **Returns:** 0, or -1 if memory runs out: then the stack is unchanged.
- **Assumes:** only `istack_push` calls it, and only when the stack is full.
- **Logic:** `double_stack` is twice `capacity`. `realloc` is asked for that
  many `int` and its result goes into `bigger`, a second pointer. If
  `bigger` is NULL, return -1. Otherwise `values = bigger` and
  `capacity = double_stack`.
- **Why a second pointer:** with `stack->values = realloc(stack->values, ...)`,
  a failure would overwrite the only pointer to the array with NULL: the
  values would leak and the stack would be broken.
- **Why store the result:** `realloc` either extends the array in place or
  moves the values to a new, larger array and frees the old one. The
  address may have changed.
- **Why its own function:** it keeps `istack_push` small.

### `istack_push`

- **Role:** puts a value on top.
- **Takes:** a stack; `value`, the `int` to push.
- **Returns:** 0, or -1 if the stack is NULL or memory runs out: then the
  stack is unchanged.
- **Assumes:** nothing.
- **Logic:** if the stack is full, `grow` first. Then the value goes into
  the first free slot, `values[count]`, and `count` goes up.
- **Why:** in `stack->count == stack->capacity && grow(stack) != 0`, `grow`
  is called only when the stack is full, because `&&` stops at the first
  false part. During `grow` the new value waits in the parameter `value`;
  it is never in the array before there is room.

### `istack_peek`

- **Role:** gives the top value without removing it.
- **Takes:** a stack; `value`, where the top value goes (may be NULL).
- **Returns:** 0, or -1 if the stack is NULL or empty: then `*value` is unchanged.
- **Assumes:** nothing.
- **Logic:** checks first, then copies `values[count - 1]` into `*value` if
  `value` is not NULL.
- **Why:** the parameter is `const istack_t *`: peek does not change the stack.

```c
int top;

istack_push(stack, 10);
istack_push(stack, 20);

istack_peek(stack, &top);     /* top is 20; the stack still holds 10, 20 */
istack_peek(stack, &top);     /* top is 20 again */
istack_pop(stack, &top);      /* top is 20; the stack now holds only 10 */
```

### `istack_pop`

- **Role:** gives the top value and removes it.
- **Takes:** a stack; `value`, where the top value goes (may be NULL).
- **Returns:** 0, or -1 if the stack is NULL or empty: then `*value` is unchanged.
- **Assumes:** nothing.
- **Logic:** the same as peek, then `count` goes down.
- **Why:** the slot is not erased; the next push overwrites it. The room
  does not shrink. Pop is written out and does not call peek (the user's
  decision).

### `istack_count`, `istack_is_empty`, `istack_capacity`

- **Role:** the values held, whether there are none, the room right now.
- **Takes:** a stack.
- **Returns:** for NULL: 0, true, 0.
- **Assumes:** nothing.
- **Logic:** each handles NULL first, then reads one field.

### `istack_to_array`

- **Role:** gives the caller a copy of the values.
- **Takes:** a stack; `n`, where the number of values goes.
- **Returns:** a new array, bottom first, with its length in `*n`. NULL and
  `*n = 0` if the stack is NULL or empty, or memory runs out. NULL if `n`
  is NULL.
- **Assumes:** the caller owns the array and frees it.
- **Logic:** `*n = 0` first. Then `malloc` for exactly `count` values, a
  copy loop from index 0, and `*n = count`.
- **Why:** `*n = 0` is set early so that every failure after it already has
  the right count. The array is a copy, so writing to it does not change
  the stack.

### Every `malloc` has its `free`

| Allocated in          | What          | Freed in                                         |
| --------------------- | ------------- | ------------------------------------------------ |
| `istack_create`       | the struct    | `istack_destroy`, or create's own failure path   |
| `istack_create`       | the array     | `istack_destroy`                                 |
| `grow` (`realloc`)    | the new array | `istack_destroy`; `realloc` frees the old array  |
| `istack_to_array`     | the copy      | the caller                                       |

## `balance.c`: the bracket checker

Claude wrote `balance.c`. It uses the stack through `istack.h` only.

**Why a stack:** the bracket opened last must be closed first, which is
last in, first out. Each opener is pushed as an `int` (a character is a
small number). Each closer pops one opener and must be its partner.

### The four lines

| Line printed                                  | Exit status | When                                              |
| --------------------------------------------- | ----------- | ------------------------------------------------- |
| `balanced: 6 pairs, deepest 3`                | 0           | end of input and the stack is empty               |
| `line 1, column 8: found ')', expected ']'`   | 1           | a closer that is not the partner of the popped opener |
| `line 1, column 12: found ')', nothing open`  | 1           | a closer when the stack is empty (pop gives -1)   |
| `end of input: 2 still open, innermost '('`   | 1           | end of input and the stack is not empty           |

If memory runs out, it prints `balance: out of memory` on `stderr` and
exits with 2 (the user's decision).

### `is_opener`, `is_closer`

- **Role:** say whether a character is one of `( [ {`, or one of `) ] }`.
- **Takes:** a character, as the `int` from `getchar`.
- **Returns:** true or false.

### `closer_of`

- **Role:** the partner of an opener: `(` gives `)`, `[` gives `]`, `{` gives `}`.
- **Takes:** an opener.
- **Returns:** its closer.
- **Assumes:** the argument is an opener. Only openers are ever pushed, so
  what pop gives back is always one.

### `no_memory`

- **Role:** prints the out-of-memory line on `stderr`.
- **Returns:** the exit status 2, so the caller can write `return no_memory();`.

### `close_bracket`

- **Role:** handles one closer.
- **Takes:** the stack; the closer; its line and column.
- **Returns:** true if the closer is the partner of the innermost open
  bracket. Otherwise it prints the error line and returns false.
- **Logic:** pops one opener. If pop gives -1, nothing is open. If
  `closer_of(opener)` is not the closer, it is the wrong kind.
- **Why:** the opener is removed even on a mismatch. The program stops at
  the first error, so the stack is not used again except to be destroyed.

### `end_of_input`

- **Role:** prints the last line when the input has ended without an error.
- **Takes:** the stack; the number of pairs; the deepest nesting.
- **Returns:** exit status 0 or 1.
- **Logic:** peek. If it gives a value, that is the innermost open bracket
  and `istack_count` is how many are still open. If it gives -1, the stack
  is empty and the input is balanced.
- **Why peek:** it only needs to look. The parameter is `const`.

### `check_input`

- **Role:** the loop: reads standard input to its end or to the first error.
- **Takes:** a new, empty stack.
- **Returns:** the exit status.
- **Logic:** `getchar` one character at a time. `column` goes up for every
  character. An opener is pushed, and `deepest` becomes the count if the
  count is larger. A closer goes to `close_bracket`; if it matches, `pairs`
  goes up. A newline adds one to `line` and sets `column` to 0.
- **Why `int character`:** `getchar` returns an `int`, because `EOF` is not
  a character.
- **Why `column` starts at 0:** it goes up before the character is looked
  at, so the first character of a line is column 1.

### `main`

- **Role:** creates the stack, runs `check_input`, destroys the stack.
- **Returns:** the exit status.
- **Why:** `check_input` has several `return`s but none of them exits the
  program. They all come back to `main`, which has one `istack_destroy`.
  So the stack is destroyed on every path. The only path without it is
  when `istack_create` gives NULL: there is nothing to destroy.

## The tests

### `tests/test_istack.c`: the unit tests

PASS or FAIL per check, a summary, exit status 1 if any failed. Each test
creates and destroys its own stacks, so `make memcheck` reports any block
left behind.

| Test                     | What it checks                                                                       | Why                                                                                         |
| ------------------------ | ------------------------------------------------------------------------------------ | ------------------------------------------------------------------------------------------- |
| `test_create`            | a new stack: count 0, empty, room 8                                                  | every other test starts from this state                                                     |
| `test_empty`             | pop and peek give -1 and leave `*value` at 99, on a new stack and on an emptied one   | required. On an emptied stack the old value is still in the array, so a missing check would show |
| `test_lifo`              | push 1, 2, 3; peek twice gives 3 and removes nothing; pop gives 3, 2, 1               | required: last in, first out                                                                |
| `test_null_value`        | pop and peek with a NULL `value`                                                     | the handout allows it; pop still removes                                                    |
| `test_grow`              | room 8 after 8 pushes, 16 after the 9th, all 9 values back in order, room still 16   | required. Catches growing one push early and losing values in `realloc`                     |
| `test_thousand`          | 1000 pushes, room 1024, 1000 pops in order                                           | required. Seven doublings; 1024 shows it doubles (adding 8 each time gives 1000)            |
| `test_to_array`          | 10 values come back bottom first; writing to the array does not change the stack     | required: bottom first and a copy. 10, so the stack has already grown                       |
| `test_to_array_none`     | NULL and `*n = 0` for an empty and a NULL stack; NULL for a NULL `n`                  | `n` starts at 7, so the 0 is seen to be written                                             |
| `test_null_stack`        | every function with a NULL stack: -1, -1, -1, 0, true, 0; destroy does nothing       | required: NULL arguments                                                                    |
| `test_two_stacks`        | two stacks keep their own values, counts and room; one grows, the other does not     | required. A shared `static` variable in `istack.c` would fail this                          |
| `test_destroy_not_empty` | destroys a stack of 20                                                               | required. Nothing can be checked after destroy, so the proof is `make memcheck`             |

Two helpers keep the tests short: `push_run` pushes n values counting up,
and `pop_run` pops n values and expects them counting down. Each returns
how many calls went wrong.

### `inputs/`, `expected/`, `regress.sh`: the regression test

`regress.sh` runs `./balance < inputs/NAME` and compares its output,
followed by a line `exit status N`, with `expected/NAME`. It prints PASS or
FAIL per file and a summary, and exits with 1 if any file differs.

The expected files were written by hand from the inputs, before `balance`
was run on them. All eight matched on the first run.

| Input              | Contents                                         | Expected line                                  | Why                                                    |
| ------------------ | ------------------------------------------------ | ---------------------------------------------- | ------------------------------------------------------ |
| `balanced.txt`     | `{[()]}` and `()[]{}` on two lines               | `balanced: 6 pairs, deepest 3`, status 0       | required. 6 openers but deepest 3: the two numbers differ |
| `deep.txt`         | 12 brackets nested, all three kinds              | `balanced: 12 pairs, deepest 12`, status 0     | required: deeper than 8, so `balance` makes the stack grow |
| `mismatch.txt`     | `f(a[1+2)`                                       | `line 1, column 8: found ')', expected ']'`, status 1 | required; the handout's own example line        |
| `nothing_open.txt` | `x = (a + b))`                                   | `line 1, column 12: found ')', nothing open`, status 1 | required; the handout's own example line       |
| `still_open.txt`   | `{ f(x`                                          | `end of input: 2 still open, innermost '('`, status 1 | required; the handout's own example line        |
| `empty.txt`        | nothing (0 bytes)                                | `balanced: 0 pairs, deepest 0`, status 0       | required                                               |
| `multiline.txt`    | four lines of C with a `(` inside a comment      | `line 4, column 1: found '}', expected ')'`, status 1 | added by Claude: line counting, the column starting over, and a bracket in a comment |
| `string_tab.txt`   | three lines of C with a tab and `"]"`            | `line 2, column 8: found ']', expected ')'`, status 1 | added by Claude: a bracket in a string, and a tab counting as one column |

### Checks that are not in `make test`

Claude ran these in scratch copies outside the repository.

- **Can the tests fail?** 16 bugs were put into copies of `istack.c`,
  `istack.h` and `balance.c`, one at a time (for example: pop does not
  lower `count`, grow adds 8, grow one push early, `to_array` top first,
  `column` not set back to 0). `make test` failed for 14 of them. The other
  two are memory bugs that only `make memcheck` reports: destroy without
  `free(stack->values)`, and `balance` without `istack_destroy`.
- **Memory running out.** With `malloc` and `realloc` replaced by versions
  that fail on a chosen call: create returns NULL with no leak when either
  `malloc` fails; a push whose `realloc` fails returns -1 and the stack
  keeps its 8 values and can be pushed to again; `to_array` returns NULL
  with `*n = 0`; `balance` prints its message and exits with 2, with no
  leak. This is not in `make test` because it needs a GNU linker option
  (`--wrap`) that macOS does not have.

## Decisions

"Settled" means the handout determines it.

| Decision                                         | Choice                                                         | Who                                   | Reason given |
| ------------------------------------------------ | -------------------------------------------------------------- | ------------------------------------- | ------------ |
| The interface, room 8, doubling, never shrinking | as the handout                                                 | settled                               | Part 1       |
| The four lines and their exit status             | as the handout                                                 | settled                               | Part 2       |
| `balance` runs out of memory                     | a message on `stderr`, exit status 2                           | the user, on Claude's recommendation  | none given   |
| Where the expected exit status is stored         | a last line `exit status N` in the expected file               | the user, on Claude's recommendation  | none given   |
| `istack_to_array` with a NULL `n`                | returns NULL                                                   | the user, on Claude's recommendation  | none given   |
| Sanitizers in plain `make test`                  | no; only `make memcheck`                                       | the user, on Claude's recommendation  | none given   |
| The field names                                  | `values`, `count`, `capacity`                                  | the user                              | none given   |
| Pop and peek                                     | each written out; pop does not call peek                       | the user                              | none given   |
| Names in `istack.c` and `istack.h`               | `stack` and `value` for the handout's `s` and `v`; `double_stack` for the new room | the user          | none given   |
| The `Makefile`                                   | written and kept by Claude                                     | the user                              | "that is for you to manage" |
| What a column is                                 | one byte: a tab is one column, and so is each byte of a character outside ASCII | Claude       | the handout says "one character at a time", which `getchar` does |
| `1 pairs`                                        | the word is always `pairs`                                     | Claude                                | the handout gives the line exactly |
| `line` and `column`                              | `long`                                                         | Claude                                | a file can have more lines than an `int` is sure to hold |
| The overflow of `2 * capacity * sizeof(int)`     | not checked                                                    | Claude                                | `malloc` fails long before a stack is that large |
| `multiline.txt`, `string_tab.txt`                | two inputs more than the six required                          | Claude                                | see the table above |
| `regress.sh` prints its own summary              | yes, so `make test` ends with two summaries                    | Claude                                | the handout asks for a summary from the unit tests; the second one counts the files |

## Part 4: break it on purpose

The user made each bug in turn, ran `make memcheck`, copied the first line
of the report, and undid the bug. The sentences on what happened in memory
were drafted by Claude from the user's reports, for the user to rewrite.

1. **Destroy the same stack twice.**
   - Where: a second `istack_destroy(stack);` at the end of
     `test_destroy_not_empty` in `tests/test_istack.c`.
   - First line of the report:
     `==29467==ERROR: AddressSanitizer: heap-use-after-free on address 0x758b517e0400 at pc 0x5cfe30a5746d bp 0x7ffc86821c50 sp 0x7ffc86821c40`
   - What happened in memory: The first call of destroy frees up the memory. Then, the second destroy reads the values
     pointer and does not execute the instruction to free a second time and instead issures the error.
2. **Push onto a stack after destroying it.**
   - Where: `istack_push(stack, 1);` after the `istack_destroy(stack);` in
     the same test.
   - First line of the report:
     `==29828==ERROR: AddressSanitizer: heap-use-after-free on address 0x6f3a853e0408 at pc 0x63abd1327713 bp 0x7fffb1dae900 sp 0x7fffb1dae8f0`
   - What happened in memory: Destroy frees the struct and then push reads count. We now have a reference to a dangling pointer.
     Push reads count, the reads touches freed memory and the sanitizer stops the program.
3. **Leave out `istack_destroy` in `balance.c`.**
   - Where: the `istack_destroy(stack);` line in `main`.
   - First line of the report:
     `==30138==ERROR: LeakSanitizer: detected memory leaks`
   - What happened in memory:  There is still memory but the reference to it is lost. There is still memory allocated when
     balance is exited, but nothing points to it any more.

After the three: `make memcheck` must pass again with no report.

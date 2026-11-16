# AI usage: HW7

*Written by Claude.*

## Tools

- **Claude (Claude Code, in VS Code).** Used throughout, at the user's
  request.

## What it was used for

- **Planning.** Claude read the HW7 handout and the project sheet's week 7
  parts and wrote a plan in two parts, concepts and implementation, with
  four decisions the handout leaves open. The user approved Claude's
  recommendation for each.
- **Setup** (at the user's request): the empty files and folders, and the
  `Makefile`, which the user asked Claude to manage.
- **`istack.h`:** the user wrote the prototypes. Claude reviewed the file
  (a missing `<stdbool.h>`, no include guard, no comments, `<stdio.h>`
  where `<stddef.h>` is needed) and, at the user's request, added the
  takes / returns / assumes comments, the guard and the includes, and later
  renamed `s` and `v` to match `istack.c`.
- **`istack.c`:** Claude wrote pseudocode for every function in the chat;
  the user approved it and chose the field names and to write pop and peek
  out separately. Claude wrote the file. The user then had Claude rename
  `s` to `stack`, `v` to `value` and `wider` to `double_stack`.
- **Explanations.** The user asked what peek is, what `bigger` points to,
  where the ninth value is while the array grows, what is on the call stack
  and what is on the heap, and why a variable cannot be named `realloc`.
  Claude answered in the chat and put the explanations in `README.md`.
- **`balance.c`, `tests/test_istack.c`, `inputs/`, `expected/`,
  `regress.sh`** (at the user's request, "continue implementing the
  completion of the code"): Claude wrote them. The expected files were
  written by hand before `balance` was run.
- **Checking the tests.** In scratch copies outside the repository, Claude
  put 16 bugs into the code one at a time to see that the tests fail, and
  replaced `malloc` and `realloc` with versions that fail on a chosen call
  to check every out-of-memory path.
- **`README.md` and this file.** Drafted by Claude for the user to rewrite.
  Part 4 is left for the user.

## What it got wrong

- Claude's first drawing of the stack in the chat put the pointer named
  `stack` beside the struct without showing which memory each is in. The
  user read it as the values being on the call stack. Claude redrew it
  with the call stack and the heap separated.
- After the rename from `s` to `stack`, one comment in `istack.c` and two
  code snippets in `README.md` still said `s`. Claude found them with a
  search and fixed them in the same step.
- Claude's first `balance.c` named its exit status constants
  `EXIT_BALANCED`, `EXIT_UNBALANCED` and `EXIT_NO_MEMORY`. Names that start
  with `E` and a capital letter are reserved for `<errno.h>`, so Claude
  renamed them to `STATUS_...` before showing the file.
- One of the 16 bugs Claude wrote to check the tests (`deepest++` inside
  the `if`) does the same as the correct code, so no test could fail.
  Claude replaced it with a real bug (counting every push), which
  `balanced.txt` catches.

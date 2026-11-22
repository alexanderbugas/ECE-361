CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -g
SAN    = -fsanitize=address,undefined

PROG = treestats

TEST      = tests/test_bst
TEST_SRCS = tests/test_bst.c bst.c
TEST_HDRS = bst.h

# BinarySearchTree.c is the original, kept for reference: it has its own main
# and a global root, so nothing here builds it.

# make builds treestats and the unit tests
all: $(PROG) $(TEST)

# treestats is built from the sources in one step, like the tests
$(PROG): treestats.c bst.c bst.h
	$(CC) $(CFLAGS) -o $@ treestats.c bst.c

# The unit tests are built from the sources in one step. -I. lets
# tests/test_bst.c find bst.h one folder up.
$(TEST): $(TEST_SRCS) $(TEST_HDRS)
	$(CC) $(CFLAGS) -I. -o $@ $(TEST_SRCS)

# make test runs the unit tests; it fails if any test fails
test: $(PROG) $(TEST)
	./$(TEST)

# make memcheck rebuilds everything with the sanitizers and runs make test.
# The clean before makes sure nothing built without them is reused; the
# clean after makes sure the next plain make does not reuse a sanitized
# build. Leaks are found on Linux only.
memcheck:
	$(MAKE) clean
	$(MAKE) CFLAGS="$(CFLAGS) $(SAN)" test
	$(MAKE) clean

# make clean removes everything make built
clean:
	rm -f $(PROG) $(TEST)

.PHONY: all test memcheck clean

CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -g
SAN    = -fsanitize=address,undefined

TEST      = tests/test_ht
TEST_SRCS = tests/test_ht.c ht.c
TEST_HDRS = ht.h

# make builds the unit tests; HW9 has no other program
all: $(TEST)

# The unit tests are built from the sources in one step. -I. lets
# tests/test_ht.c find ht.h one folder up.
$(TEST): $(TEST_SRCS) $(TEST_HDRS)
	$(CC) $(CFLAGS) -I. -o $@ $(TEST_SRCS)

# make test runs the unit tests; it fails if any test fails
test: $(TEST)
	./$(TEST)

# make memcheck rebuilds the tests with the sanitizers and runs make test.
# The clean before makes sure nothing built without them is reused; the
# clean after makes sure the next plain make does not reuse a sanitized
# build. Leaks are found on Linux only.
memcheck:
	$(MAKE) clean
	$(MAKE) CFLAGS="$(CFLAGS) $(SAN)" test
	$(MAKE) clean

# make clean removes everything make built
clean:
	rm -f $(TEST)

.PHONY: all test memcheck clean

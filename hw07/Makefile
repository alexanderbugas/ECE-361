CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -g
SAN    = -fsanitize=address,undefined

PROG = balance
OBJS = balance.o istack.o

TEST      = tests/test_istack
TEST_SRCS = tests/test_istack.c istack.c
TEST_HDRS = istack.h

# make builds balance from the checker and the stack
all: $(PROG)

$(PROG): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

# Each .o depends on its .c and on every header that .c includes, so that
# changing a header rebuilds everything that uses it.
# If you add or remove an #include, update the matching line here.
balance.o: balance.c istack.h
istack.o:  istack.c istack.h

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# The unit tests are built from the sources in one step, so they never
# share an object with balance. -I. lets tests/test_istack.c find istack.h
# one folder up.
$(TEST): $(TEST_SRCS) $(TEST_HDRS)
	$(CC) $(CFLAGS) -I. -o $@ $(TEST_SRCS)

# make test runs the unit tests, then the regression test; it fails if
# either fails
test: $(PROG) $(TEST)
	./$(TEST)
	sh regress.sh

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
	rm -f $(PROG) $(OBJS) $(TEST)

.PHONY: all test memcheck clean

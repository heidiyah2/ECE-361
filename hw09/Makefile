CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -g
SANITIZE = -fsanitize=address,undefined

.PHONY: all test memcheck clean

all: ht.o tests/test_ht

ht.o: ht.c ht.h

tests/test_ht: tests/test_ht.o ht.o
	$(CC) $(CFLAGS) -o $@ tests/test_ht.o ht.o

tests/test_ht.o: tests/test_ht.c ht.h
	$(CC) $(CFLAGS) -I. -c -o $@ $<

test: tests/test_ht
	./tests/test_ht

# rebuild everything with the sanitizers, then run the tests; clean again
# afterwards (keeping the test's exit status) so no sanitized object is left
# behind to mix with a later plain build
memcheck:
	$(MAKE) clean
	$(MAKE) test CFLAGS="$(CFLAGS) $(SANITIZE)"; status=$$?; $(MAKE) clean; exit $$status

clean:
	rm -f ht.o tests/test_ht tests/test_ht.o

CC = gcc
# Handout: gcc -std=c11 -Wall -Wextra, no warnings, clean under the sanitizers.
CFLAGS = -std=c11 -Wall -Wextra -g -fsanitize=address,undefined
LDLIBS = -lm

# Every module except main.c; the program and every test link these.
MODULES = aux.c clock.c fsm.c iom361_r4.c report.c scenario.c sensor.c status.c store.c
MODULE_OBJS = $(MODULES:.c=.o)

# One unit-test program per module, in tests/
TESTS = tests/test_sensor tests/test_store tests/test_aux tests/test_report tests/test_status tests/test_clock

.PHONY: all test clean
# Keep tests/*.o (make deletes "intermediate" files by default), so an
# unchanged test is not recompiled on every make test.
.SECONDARY:

all: dishwasher

dishwasher: main.o $(MODULE_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

# Each test program = its own .c file + the shared check() helper + all the modules
tests/test_%: tests/test_%.o tests/check.o $(MODULE_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

# -I. lets tests/*.c write #include "store.h" for headers in project/
%.o: %.c
	$(CC) $(CFLAGS) -I. -c $< -o $@

# Header dependencies: every header each .c file includes, directly or
# through another header. Update these whenever an #include changes.
main.o:   main.c iom361_r4.h sensor.h fsm.h status.h store.h aux.h clock.h scenario.h report.h
aux.o:    aux.c aux.h sensor.h iom361_r4.h
clock.o:  clock.c clock.h
fsm.o:    fsm.c fsm.h sensor.h iom361_r4.h
iom361_r4.o: iom361_r4.c iom361_r4.h
report.o: report.c report.h store.h sensor.h iom361_r4.h fsm.h clock.h
scenario.o: scenario.c scenario.h
sensor.o: sensor.c sensor.h iom361_r4.h
status.o: status.c status.h fsm.h sensor.h iom361_r4.h
store.o:  store.c store.h sensor.h iom361_r4.h fsm.h

tests/check.o:       tests/check.c tests/check.h
tests/test_sensor.o: tests/test_sensor.c tests/check.h sensor.h iom361_r4.h
tests/test_store.o:  tests/test_store.c tests/check.h store.h sensor.h iom361_r4.h fsm.h
tests/test_aux.o:    tests/test_aux.c tests/check.h aux.h sensor.h iom361_r4.h
tests/test_report.o: tests/test_report.c tests/check.h report.h store.h sensor.h iom361_r4.h fsm.h
tests/test_status.o: tests/test_status.c tests/check.h status.h fsm.h sensor.h iom361_r4.h
tests/test_clock.o:  tests/test_clock.c tests/check.h clock.h

# Builds dishwasher and every test, runs them, and ends with one line:
# "make test: N passed, M failed".
test: dishwasher $(TESTS)
	@sh tests/run_tests.sh $(TESTS)

clean:
	rm -f dishwasher main.o $(MODULE_OBJS) $(TESTS) tests/*.o

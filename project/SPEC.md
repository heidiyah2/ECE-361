# ECE-361 Final Project
## My Device: Dishwasher

## States and Events:
| State   | Meaning                              |
|---------|--------------------------------------|
| IDLE    | waiting for START (initial state)    |
| PREWASH | cold water spray                     |
| WASH    | hot water spray, heater on as needed |
| DRY     | fan on until dry                     |
| DONE    | program finished                     |

### Comment On the Given States:

The five states are a good fit for the dishwasher because each one matches a physical phase with its own outputs. Because of this, the state alone decides which outputs are allowed and which RGB color is shown, and each phase's time limit belongs to exactly one state. DONE and IDLE are similar since both have everything off, but it shows that the user the program finished and requires the door to be opened before a new START so a finished load can't be washed again by accident. The only thing I would have changed is adding PAUSED as a state rather than as a paused bit in the status word, since three states (PREWASH, WASH, and DRY) can technically have everything off despite the definition of the states depending on the actions in the table above. However, a single PAUSED state would not work without also remembering which phase to return to so the flag works well with the states given above without adding extra work, but the downside is the given states don't describe everything the dishwasher can be doing.

### State Machine Diagram:
![Dishwasher state machine](FSM_Diagram.png)

### Events:
| Event          | Meaning                                     |
|----------------|---------------------------------------------|
| E_NONE         | nothing happened this tick                  |
| E_START_CLOSED | START pressed with the door closed          |
| E_START_OPEN   | START pressed with the door open            |
| E_DOOR_CLOSE   | door closed                                 |
| E_DOOR_OPEN    | door opened                                 |
| E_TIME_UP      | the phase's time limit is reached           |
| E_DRY_ENOUGH   | humidity below 40 %RH                       |
| E_TEMP_LOW     | temperature below 53.0 °C                   |
| E_TEMP_HIGH    | temperature at or above 55.0 °C             |

### Transition Table:
| State   | Event          | Next State | Action          |
|---------|----------------|------------|-----------------|
| IDLE    | E_START_CLOSED | PREWASH    | A_START_PREWASH |
| IDLE    | E_START_OPEN   | PREWASH    | A_START_PAUSED  |
| PREWASH | E_DOOR_OPEN    | PREWASH    | A_PAUSE         |
| PREWASH | E_DOOR_CLOSE   | PREWASH    | A_RESUME        |
| PREWASH | E_TIME_UP      | WASH       | A_START_WASH    |
| WASH    | E_DOOR_OPEN    | WASH       | A_PAUSE         |
| WASH    | E_DOOR_CLOSE   | WASH       | A_RESUME        |
| WASH    | E_TIME_UP      | DRY        | A_START_DRY     |
| WASH    | E_TEMP_LOW     | WASH       | A_HEATER_ON     |
| WASH    | E_TEMP_HIGH    | WASH       | A_HEATER_OFF    |
| DRY     | E_DOOR_OPEN    | DRY        | A_PAUSE         |
| DRY     | E_DOOR_CLOSE   | DRY        | A_RESUME        |
| DRY     | E_TIME_UP      | DONE       | A_FINISH        |
| DRY     | E_DRY_ENOUGH   | DONE       | A_FINISH        |
| DONE    | E_DOOR_OPEN    | IDLE       | A_NONE          |

Every state and event pair not listed stays in the same state with A_NONE. An out-of-range state or event gives IDLE with A_UNDEFINED.

## Bit Layouts and RGB Colors:

Status word bits:

| Bits | Field  | Meaning                                          |
|------|--------|--------------------------------------------------|
| 0    | pump   | 1 = spray pump on                                |
| 1    | heater | 1 = heater on                                    |
| 2    | fan    | 1 = fan on                                       |
| 3    | paused | 1 = paused (door open during a phase)            |
| 4–6  | state  | 0 IDLE, 1 PREWASH, 2 WASH, 3 DRY, 4 DONE         |
| 7–31 | unused | always 0                                         |

Examples: `0x00000011` = PREWASH, pump on. `0x00000023` = WASH, pump and heater on. `0x00000018` = PREWASH, paused, everything off.

LED bits:

| Bit | LED        | On means       |
|-----|------------|----------------|
| 0   | SPRAY_PUMP | spray pump on  |
| 1   | HEATER     | heater on      |
| 2   | FAN        | drying fan on  |

The LED bits match bits 0–2 of the status word.

RGB LED: IDLE-black (off), PREWASH-white, WASH-blue, DRY-yellow, DONE-green (matches state diagram above).

## Records:

`record_t` (store.h) holds one tick of the dishwasher's history. main builds one record per tick and inserts a copy into the store.

| Field           | Type        | Holds                                                  |
|-----------------|-------------|--------------------------------------------------------|
| `reading`       | `reading_t` | the timestamp, temperature (°C) and humidity (%RH)     |
| `current_state` | `state_t`   | the state at that moment                               |
| `status_word`   | `uint32_t`  | the packed status word for this tick (see Bit Layouts) |

`record_compare(a, b)` orders records by key K3, state first, then timestamp:
1. Compare `current_state` (in enum order: IDLE, PREWASH, WASH, DRY, DONE). If they differ, that decides the order.
2. Only if the states are equal, compare `reading.timestamp`.
3. Returns -1 if a comes before b, 1 if a comes after b, and 0 if both state and timestamp are equal.

Temperature, humidity and the status word are not part of the key. Two records with equal keys are both kept (see Record Keeping).

What an in-order walk of the tree gives: the records grouped by state in enum order (all IDLE, then all PREWASH, WASH, DRY, DONE), and within each state in time order. Records with equal keys come out in the order they arrived, because equal keys are inserted to the right. Since states are grouped, the walk is not the order things happened: the IDLE records from after DONE (once the door opens) come out together with the first IDLE records, before any PREWASH record.

## Circular Buffer:

The circular buffer (aux.c) keeps the last N = 20 readings (`AUX_N` in aux.h). It is a fixed array `items[AUX_N]` with two values that track where things are:

| Field   | Type     | Holds                                    |
|---------|----------|------------------------------------------|
| `head`  | `size_t` | the index where the next reading goes    |
| `count` | `int`    | how many readings are stored, 0 to N     |

1. Adding: the reading is written at `head`, then `head` moves forward one slot and wraps from N − 1 back to 0. `count` goes up by one until it reaches N, then stays at N.
2. Newest: always the slot just before `head`, i.e. `(head + N − 1) % N`.
3. The i-th newest (i = 0 is the newest): `(head + N − 1 − i) % N`. N is added before subtracting because `head` is unsigned, so the value never goes below 0.
4. Oldest: `count − 1` slots back from the newest, at `(head + N − count) % N`. Once the buffer is full (`count` = N), that is the slot at `head` itself, which is why the next add overwrites the oldest reading.

Compared with a linked-list queue: a linked-list queue could also keep the last 20 readings by adding each new reading as a node at the tail and removing the node at the head once there are more than 20. The cost of each operation:
- Add: O(1) for both, but the linked list calls malloc for every new node and free for every removed one and each node also stores a pointer, while the circular buffer allocates once and only overwrites a slot.
- Get the i-th newest: O(1) in the circular buffer because the index is computed directly from `head`, but O(n) in a singly linked list because the nodes must be followed from the head one by one.
- Count and is_full: O(1) for both if the list keeps a count.
- Destroy: O(1) for the circular buffer (one free), but O(n) for the list which must free every node.

The linked list's advantage is that it has no fixed size, but the dishwasher only ever needs the last N readings, so a fixed array with a head index and a count is simpler, faster to read from, and can never run out of memory after it is created.

## Report Definition:
`./dishwasher scenario.txt --report` replays the scenario without printing a trace, then prints only the report.

1. Readings: every record in the store (one per tick), visited by an in-order walk, so by state and then by timestamp. Reading n is the n-th record visited, counting from 1.
2. Value averaged: the humidity of each reading, already rounded to 0.1 %RH by the sensor.
3. Moving average: the mean of the last W readings in walk order (readings n−W+1 through n). W = 20 (`REPORT_W` in report.h) and must be at least 1.
4. When a line prints: after reading n, if n ≥ W and n % 10 == 0. A run with fewer than W readings prints nothing, and readings after the last multiple of 10 are not printed.
5. Rounding: the average is rounded to 0.1 %RH, half away from zero (54.35 → 54.4).
6. Line format: `YYYY-MM-DD HH:MM:SS state=STATE n=N rh_avg=X.X`, where the time and state are reading n's.

Example (scenario 6): `2026-11-20 14:00:16 state=PREWASH n=20 rh_avg=54.4`

## Operating Rules:

- START with the door closed runs PREWASH, START with the door open begins a paused PREWASH.
- PREWASH runs for 90 ticks.
- WASH runs for 240 ticks, during which the heater turns on below $53.0^\circ\mathrm{C}$, off at $55.0^\circ\mathrm{C}$.
- DRY runs the fan until below $40$ %RH or at most 600 ticks.
- DONE returns to IDLE when door opens.
- Opening the door during PREWASH, WASH, or DRY pauses the program (with everything off) until the door is closed.

### Silent Rules and Decisions:
Clock:
1. Has its own module so unit tests can reach it, and main is not cluttered.
2. Advances at the end of each tick so that tick 0 is exactly the start time.

Record Keeping:
1. If two records with the same state and timestamp occur, both will be kept and stored in order of arrival.
2. Finding a record with two equal keys will return the first stored in line with item 1.

State Machine:
1. The code that turns a reading and switch register into events lives in fsm module because it needs state and switches info from fsm, and main does not have to know those things.
2. Event->state and state->action functions live in fsm, as they deal directly with states.
3. When several events occur in one tick the priority is as follows: door, START, time up, dry enough, then temperature.
    1. This means START in the same tick as the humidity dropping below $40$ %RH will extend the phase by 1 tick.
4. If A_UNDEFINED appears: turn everything off, go back to IDLE, return error (from fsm to main), main handles stderr print.

START:
1. START at very first tick counts as a press. The door state is loaded first in `prev_switches` so a start press is counted in the first tick.
2. START only does something in IDLE. A START press in PREWASH, WASH, or DRY (running or paused) and in DONE is ignored.
3. In DONE the door must be opened (back to IDLE) before a new START can begin another cycle.

Heater:
Implied by the operation steps above, between $53.0^\circ\mathrm{C}$ and $55.0^\circ\mathrm{C}$ the heater keeps its previous state. This behavior is known as hysteresis, which is where the current state is dependent on the history. 
1. At the beginning of the WASH cycle, the temperature will be measured to determine if the heater should be on or not, so that if the water is already above $55.0^\circ\mathrm{C}$ when WASH starts, the heater will start off. If the temp is below $53.0^\circ\mathrm{C}$ the heater starts on.
2. The heater state is stored when pausing: if the heater was on before pause it will be turned on after pause, if it was off before pause the current temperature will be checked and the heater will be turned on only if the temp is below $53.0^\circ\mathrm{C}$.
3. If the temp is somehow $>= 55.0^\circ\mathrm{C}$ and heater was previously on, after resuming the heater will be on for another tick and then turned off when the temp is evaluated on the next tick (step 4 under Pause).

Pause:
1. The event of the door opening while in `PREWASH`, `WASH`, or `DRY` triggers a pause action, which remembers if the heater was on or off, turns everything off, and "freezes" the timer by storing the pause start time then adding the pause time to the phase start upon resuming. Closing the door resumes the state.
2. Only door events are recognized while in pause.
3. If door is opened in last tick of a phase, resuming starts the next phase immediately.
4. If the temp is somehow $>= 55.0^\circ\mathrm{C}$ and heater was previously on, after resuming the heater will be on for another tick and then turned off when the temp is evaluated on the next tick (step 3 under Heater).

Report:
1. Changing the parameter `W` will not change how often readings are printed (every 10) due to one of the conditions for printing being `n % 10 == 0`.
2. The moving average is across entire dishwasher run (across states).
3. Because the BST (binary search tree) containing records orders by state then timestamp, readings from the final IDLE will be reported after initial IDLE readings.
4. To avoid rounding errors each value is converted to a whole integer (tenths), and converted back only when printing (round manually again).
5. Printing is handled by report_print within the report module (not main).

Scenarios:
1. Must start at tick 0 (as in HW06).
2. Values hold between lines: each tick uses the last line at or before it.
3. `#` starts a comment, either on a full line or at the end of a line. Blank lines are skipped.
4. The first line that isn't a comment or blank must be `start <timestamp>`. Nothing else may follow on that line except a comment.
5. Each line after it has exactly four fields: `tick temp rh switches`.
    1. tick is a whole number; temp and rh are decimal numbers.
    2. switches is in hexadecimal. The `0x` is optional, so `0x3` and `3` mean the same.
    3. Anything after the four fields, other than a comment, makes the line wrong.
6. Ticks must be strictly increasing, so the same tick can't appear twice.
7. At most 1000 data lines (`SCENARIO_MAX_LINES`).
8. The file needs the `start` line and at least one data line.
9. Error line numbers count every line in the file, comments and blank lines included.
10. The run ends at the last line's tick, so a final "last tick" line sets how long the run is.

### main.c Error Handling and Reasoning:

| Error | Result | Why |
|---|---|---|
| Bad arguments, file won't open, bad scenario line, `iom361_initialize` fails | `return 1` | nothing allocated yet, nothing to free |
| `store_create` / `aux_create` returns NULL | `goto cleanup` | out of memory; frees whichever one succeeded |
| `scenario_at` returns NULL | `goto cleanup` | no input for this tick |
| `sensor_read` or switch read fails | `goto cleanup` | no trustworthy input to give fsm |
| LED or RGB write fails | `goto cleanup` | the "hardware" no longer matches what the program believes |
| `status_pack`, `aux_add`, `clock_format` fails | `goto cleanup` | only possible through a bug; don't print a wrong trace |
| `store_insert` fails | `goto cleanup` | out of memory; the record would be lost |
| **`fsm_step` returns -1** | **print, continue** | fsm already moved to a safe state (all off, IDLE); the tick finishes and the trace shows it |

### Answer to question from handout "what would happen to your device on 19 January 2038 if time_t were 32 bits?": 
Each tick the time is updated with `c->now++` in `clock_tick`. If `now` is already at the max `time_t` value of $2^{31}-1$ (32-bit signed) then signed integer overflow occurs, which is undefined behavior. On most hardware the value wraps to the most negative value, which would be in the year $1901$. On my personal machine tested with a scratch scenario, my device worked normally since `time_t` is 64-bits on my Linux machine. On a system with a 32-bit `time_t`, my device would likely "jump" back in time 136 years to 1901 due to the signed overflow, then when `phase_over` calculates `end - phase_start` the difference overflows again (undefined behavior). If both times the values wrap according to 2's complement, the device would likely work as expected since both wraps would cancel each other out. When records are stored in the BST the 1901 timestamp entries would be sorted to before the entries that truly came first, disturbing the intended order of the tree. Also in practice, the `-fsanitize=undefined` compiler flag would report the first overflow.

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

## Operating Rules:

- START with the door closed runs PREWASH
- PREWASH runs for 90 ticks.
- WASH runs for 240 ticks, during which the heater turns on below $53.0^\circ\mathrm{C}$, off at $55.0^\circ\mathrm{C}$.
- DRY runs the fan until below $40$% RH or at most 600 ticks.
- DONE returns to IDLE when door opens.

### Silent Rules and Decisions:
Clock:
1. Has it's own module so unit tests can reach it, and main is not cluttered.
Answer to question from handout "what would happen to your device on 19 January 2038 if time_t were 32 bits?": This is the same issue with Y2K, there would likely be an integer overflow and time would roll over to 1901, but signed overflow is undefined behavior. 

Record Keeping:
1. If two records with the same timestamp occur, both will be kept and stored in order of arrival.

Heater:
General Operation: 
Implied by the operation steps above, between $53.0^\circ\mathrm{C}$ and $55.0^\circ\mathrm{C}$ the heater keeps its previous state. This behavior is known as hysteresis, which is an effect observed in nature where the state is dependent on the history. 
1. At the beginning of the WASH cycle, the temperature will be measured to determine if the heater should be on or not, so that if the water is already above $55.0^\circ\mathrm{C}$ when WASH starts, the heater will stay off. If temp is above $53.0^\circ\mathrm{C}$ keep heater off.
2. For after pause, if heater was on turn on again, if off check if below $53.0^\circ\mathrm{C}$ and turn on if so.
3. If temp is somehow $>= 55.0^\circ\mathrm{C}$ and heater was previously on, allow heater to resume on for another tick and evaluate the temp on the next tick (step 5 under Pause).

Pause:
1. The event of the door opening while in a state triggers a pause action, which freezes the timer and remembers the state of things. Closing resumes.
2. Only door events are recognized while in pause.
3. Remember start of cycle, start of pause, add pause length to phase start when pause ends (update elapsed time).
4. If door is opened in last tick of phase, upon resume time limit is checked and will end the phase without resuming first (taking up a tick).
5. If temp is somehow $>= 55.0^\circ\mathrm{C}$ and heater was previously on, allow heater to resume on for another tick and evaluate the temp on the next tick (step 3 under Heater).
6. Resuming from a pause at last phase tick starts the next phase on resume.

Random (sort later):
- Code that turns a reading and switch register into events lives in fsm module.
- event to state and state to action functions live in fsm, as they deal directly with states
- Several events in one tick:
    - Door takes priority, then START, time up, dry enough, temperature.
- Phase lengths exactly t + 89 (90 total traces)
- A_UNDEFINED appears: turn everything off, go back to IDLE, return error (from fsm to main), main handles stderr print.
- RGB: IDLE-black, PREWASH-white, WASH-blue, DRY-yellow, DONE-green
- START at very first tick counts as press.
- START is lost if the door closes on the same tick
    - related somewhat: first tick with door closed and start pressed misses start, stays in IDLE forever. Load door state first in prev_switches so start is counted at beginning of scenario.
- A temperature between -0.05 and 0 °C rounds to -0.0 and prints as `temp=-0.0`. Left as is: scenario values have 0.1 precision, so this can't happen in a scenario, and exactly 0.0 reads as 0.0.
- START only does something in IDLE. A START press in PREWASH, WASH, or DRY (running or paused) and in DONE is ignored.
- In DONE the door must be opened (back to IDLE) before a new START can begin another cycle.

Scenarios:
- Must start at tick 0 (as in HW06)

Report:
- Changing the parameter `W` will not change how often readings are printed (every 10) due to one of the conditions for printing being `n % 10 == 0`.
- The moving average is across entire dishwasher run (across states).
- Because the BST (binary search tree) containing records orders by state then timestamp, readings from the final IDLE will be reported after initial IDLE readings.
- To avoid rounding errors: convert each value to whole integer, convert back only when printing (round manually again).
- Printing is handled by report_print within the report module (not main).

Unit tests:
- Circular buffer wrap-around: the aux unit tests check the buffer's contents after wrapping (the order from oldest to newest after 45 readings), and scenario 2 checks that wrapping is safe while the program runs (the trace matches and the sanitizers stay clean). The trace itself does not show the buffer, so the dishwasher needs no print function for it.

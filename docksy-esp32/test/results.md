# Test results

## Run 1: desk setup
**Goal:** check that Desk Buddy notices every pickup and ignores everything else.

### How I tested it
The ESP32 showed me which action to do for each of 100 trials: 60 lifts and 40 things that should be ignored. I did each one by hand, then compared the action with what the sensor logged. The order was fixed, not random.

| Test | Result |
|---|---|
| Lifts detected | 60 of 60 |
| Long lifts that gave a warning | 50 of 50 |
| 1-second lifts with no warning | 10 of 10 |
| Desk bumps with no false alarm | 8 of 10 |
| Nudges with no false alarm | 7 of 10 |
| Metal or magnet nearby, no false alarm | 10 of 10 |
| Cable tug or hand wave, no false alarm | 10 of 10 |

### Next steps
- Use a fitted phone slot to stop the sliding, then repeat the 100 trials
- Record how long each pickup lasts
- Run it for 6 hours to measure false alarms per hour
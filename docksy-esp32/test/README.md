Desk Buddy
Desk Buddy, nicknamed Docksy, is an ESP32 desk companion I built to keep me off my phone while I work. My phone sits in front of a magnetic sensor. If I pick it up, Desk Buddy gives me 2 seconds to put it back, then sounds a buzzer and raises a small arm until I do. An OLED face goes from happy to suspicious to angry along the way.

Built with: ESP32, C++ (Arduino framework, PlatformIO), Hall-effect sensor, OLED display, servo motor, SolidWorks

How it works
A small magnet on my phone sits in front of an A1301 Hall sensor, which turns magnetic field into a voltage.

Baseline: at startup, the ESP32 records the sensor's voltage with no phone nearby.
Averaging: each reading is the average of 20 samples, which reduces noise.
Two thresholds: a change of 250 mV or more means the phone is down, and 150 mV or less means it was lifted. In between, the code keeps its last answer, so a small wobble can't make it flip back and forth.
Timing: a 2-second timer separates a quick lift from a real distraction.
Motion: a servo raises the arm when the warning starts and lowers it when the phone comes back.
Logging: each pickup records when it happened, how long the phone was away and whether the warning went off.
The sensor runs on 5 V, but the ESP32's pins are only safe up to 3.3 V, so two 10K resistors halve the signal before it reaches the board.

Testing
I ran 100 trials on a desk prototype, without the servo arm: 60 real lifts, and 40 actions that should be ignored. The ESP32 prompted each action in a fixed order, I did it by hand, and I compared it with the sensor log.

Action	Passed
Lift for 4 seconds	30 of 30
Lift for 1 second, no warning expected	10 of 10
Slow lift	10 of 10
Lift with the other hand	10 of 10
Bump the desk	8 of 10
Nudge the phone	8 of 10
Metal or a magnet nearby	10 of 10
Tug the cable or wave a hand	9 of 10
It detected 60 of 60 lifts, with 5 false alarms in the 40 non-lift trials. In three lift trials, the log also shows a brief extra "removed" as I put the phone back, which I didn't count in the 5.

The full results are in test/results.md, and the raw log is in test/first_test.txt.

What I found
The false alarms looked random until I went through the sensor log. With the phone in the right spot, the reading changed by about 1,227 mV. Just before one false alarm, it was only 208 mV. The phone had slid sideways, so the magnet was no longer lined up with the sensor.

That made it mainly a mechanical problem, so I left the thresholds alone. The body I designed has a fitted slot to limit that sliding.

Mechanical design
I designed the body in SolidWorks for 3D printing. It has a fitted phone slot with the sensor behind the back wall, a window for the OLED, and a side housing for the servo that moves the arm.

Credits
The eye animation is adapted from the free OLED Robot Eyes Generator.
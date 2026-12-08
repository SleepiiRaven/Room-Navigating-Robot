# Robot Operator Instructions
This is for COMP 462's Final Project
Written by Morgan McMurray and Emma Schwartz

The robot drives forward in a straight line, steers around obstacles, and stops on its own at the end wall of the course. It steers using its two wheel counters and sees obstacles with its two front ultrasonic sensors.

## What you need

- The robot with **6 AA batteries** installed
- A spare set of 6 AA batteries
- The course: a start line, some obstacles, and a flat end wall facing the start
- Optional: a USB cable and a serial terminal (115200 baud) to watch the robot's logs

## Before each run

1. **Check the batteries.** Each battery should measure above 1V. If it doesn't, you should replace it.
2. **Check the sensors.** Nothing (wires, tape, fingers, dust) should hang in front of the two ultrasonic sensors.
3. **Place the robot** behind the start line, pointing straight at the end wall. The direction it faces when you press start is the direction it will hold.

## Safety

- **To stop the robot at any time, flip the power switch off.** Pressing **RESET** on the Tiva board also stops the motors immediately.
- Keep the path clear of people, bags, and cables. Stay at least 1 m away from the robot while the LED is **white**; the wheels can move at any time.
- The start tune is the warning that the robot is about to move. Step back when you hear it.
- Keep fingers, hair, and loose clothing away from the wheels while the robot is on.
- Do not pick up the robot while it is running. Turn it off first.
- Use only AA batteries of the same type and charge level. Remove them if they get hot, leak, or swell.
- If anything smells hot or smokes, turn the power off and remove the batteries.

## Starting up the robot

1. Turn the robot on with the power switch (or press the **RESET** button on the Tiva board).
2. The LED turns **yellow** for about 2 seconds while the robot sets up.
3. The LED starts **blinking blue** when the robot is ready and waiting to start.
4. To start, press and hold **both buttons** on the Tiva board. After about **half a second** the LED turns **solid green**: the start is armed. **Let go** of the buttons when you're ready. The robot plays a short start tune so people can step back. When the tune ends, the LED turns **white** and the robot starts driving.

## During the run

- The LED stays **white** the whole time the robot is running and its wheels may move
- The robot speeds up over the first moment, then drives straight
- If an obstacle comes within about **35 cm**, the robot turns away from it, drives about **30 cm** past it, then turns back to its original direction
- The robot never turns more than **90 degrees** away from its starting direction. It never drives backward. If it still sees an obstacle at 90 degrees, it pivots back the other way and tries the other side, up to 90 degrees
- Near the end of the course, when both sensors see the wall, it slows down instead of turning away

Do not pick up or push the robot during a run.

## End of the run
The robot should eventually come to a stop. Your next step will vary based on the color of the LED
- **Solid green**: Finished: it reached the end wall. You should turn the robot off or press RESET to try the course again.
- **Flashing red**: It stopped because of an error. Connect it with a USB cable to your computer, and the serial terminal will show the exact error message. (It will repeat the error infinitely to give you time to check it).

## Troubleshooting

| Error message / symptom | Cause | Fix |
|---|---|---|
| Robot drives into an obstacle without turning, *or* infinitely turns | An ultrasonic sensor is unplugged, loose, or blocked, so it reads "nothing ahead" | Check both sensors' wires and that nothing is in front of them |
| `Stuck: blocked on both sides` | It turned 90 degrees both ways and something was in front of it the whole time | Clear a path, put the robot back at the start, press RESET |
| `Course overrun: no end wall found` | It drove much farther than the course (twice its length) or ran over 2 minutes without seeing the end wall | Make sure the end wall is flat and faces the robot; check that it was pointed at the wall at the start |
| Motors whine but the robot does not move | Batteries too weak or one missing | Replace all 6 batteries |
| Robot restarts by itself (LED goes yellow again) | Battery voltage dropping when the motors start | Replace all 6 batteries |
| Nothing happens when pressing the buttons | Buttons not held together long enough | Hold both buttons together for half a second, then release |

## After the run

1. Turn the robot off with the power switch.
2. Take the batteries out if the robot will sit unused for a while.

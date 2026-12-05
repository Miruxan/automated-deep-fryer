# Automated Deep Fryer (Arduino Nano)

An Arduino-controlled strainer lifter for a small food-stall deep fryer. You set a frying time, press start, and when the timer ends a stepper motor lifts the strainer, shakes the oil off the food, moves it over to a tray and returns to the start position, ready for the next batch. A 20x4 LCD shows the oil temperature, the countdown and the current mode.

Final year project for the Diploma in Electronic Engineering, MARA Japan Industrial Institute (January - June 2023).

| Front | Side |
|---|---|
| ![Front view](images/front2.jpg) | ![Side view with strainer and stepper motor](images/side.jpg) |

## How it works

1. Turn **rotary encoder 1** to set the target temperature and **rotary encoder 2** to set the frying time (both change in steps of 10).
2. Press the **green button** to start. The countdown is timed by a DS1307 real-time clock and the LCD shows `Mode : Frying`.
3. Press the **red button** during the countdown to stop and reset it.
4. When the time is up (`Mode : Tossing`) the stepper motor lifts the strainer, shakes it four times to drain the oil, moves it over the tray, waits 3 seconds, then returns it to the start position (`Mode : Ready`).

The oil temperature is measured by a Type-K thermocouple through a MAX6675 module and shown on the LCD. The sketch only reads and displays the temperature; it does not switch the fryer's heating, which is set on the fryer itself.

The flow chart is in [`docs/flowchart.png`](docs/flowchart.png).

## Hardware

![Electronics assembly inside the control box](images/electronicPart.jpeg)

| Part | Qty | Cost (RM) |
|---|---|---|
| Arduino Nano | 1 | 24.90 |
| Thermocouple Type-K with MAX6675 module | 1 | 16.51 |
| DS1307 TinyRTC module | 1 | 4.00 |
| TCA9548A I2C multiplexer | 1 | 4.00 |
| 20x4 LCD with I2C backpack | 1 | 19.00 |
| Nema 23 stepper motor | 1 | 54.53 |
| TB6600 stepper motor driver | 1 | 29.69 |
| Rotary encoder (KY-040) | 2 | 9.00 |
| Illuminated push button (red and green) | 2 | 3.80 |
| Push button used as the strainer home switch | 1 | - |
| Adjustable step-down voltage regulator (set to 7 V for the Nano) | 1 | - |
| Buzzer (listed in the report, not used in this sketch) | 1 | - |
| 12 V 8 A power supply | 1 | 25.00 |
| Potentiometer | 1 | 0.70 |
| Jumper wires | - | 0.90 |
| **Electronics total (priced items)** | | **192.03** |

Mechanical parts:

| Part | Qty | Cost (RM) |
|---|---|---|
| Table-top deep fryer | 1 | 170.00 |
| Electrical box | 1 | 13.50 |
| Strainer | 1 | 6.49 |
| Slotted angle steel | 2 | 6.60 |
| Bearing | 3 | 15.00 |
| 8 mm shaft, 400 mm | 1 | 20.80 |
| Flexible coupling | 2 | 10.98 |
| Steel plate | 1 | 20.00 |
| Double-sided perforated (donut) board | 2 | 8.00 |
| Pair of gears | 1 | - |
| **Mechanical total (priced items)** | | **271.37** |

Gears were added between the motor and the strainer shaft to increase the lifting torque.

### Diagrams

| Block diagram | Schematic (Fritzing) | Layout (Fritzing) |
|---|---|---|
| ![Block diagram](hardware/block_diagram.png) | ![Schematic](hardware/schematic_diagram.png) | ![Layout](hardware/layout_diagram.png) |

### Pin connections (Arduino Nano)

| Nano pin | Connected to |
|---|---|
| D2, D3 | Rotary encoder 1 (temperature): CLK, DT |
| A1, A2 | Rotary encoder 2 (time): CLK, DT |
| D4 | Green LED |
| D5 | Red LED |
| D6 | Green button (start) |
| D7 | Red button (stop) |
| D8 | TB6600 DIR |
| D9 | TB6600 STEP (PUL) |
| D11 | TB6600 ENABLE |
| D10 | MAX6675 CS |
| D12 | MAX6675 SO |
| D13 | MAX6675 SCK |
| A6 | Strainer home switch |
| A4, A5 (SDA, SCL) | TCA9548A I2C multiplexer (address 0x70) |

Behind the multiplexer: channel 0 is the DS1307 RTC and channel 2 is the 20x4 LCD (address 0x27). The Nano can only talk to one I2C device at a time here, so the sketch switches the multiplexer channel before each LCD or RTC access.

Power: the 12 V 8 A supply feeds the TB6600 driver and the stepper motor. A step-down regulator (set to 7 V per the report; drawn as a generic regulator symbol in the schematic) powers the Nano.

## Firmware

The sketch is in [`firmware/automated_deep_fryer/`](firmware/automated_deep_fryer/automated_deep_fryer.ino). Open it in the Arduino IDE, select **Arduino Nano**, and install these libraries from the Library Manager:

- `LiquidCrystal_I2C`
- `RTClib` (for the DS1307)
- a MAX6675 library that provides `max6675.h`

## Test result

Straining test with different food weights:

| Food weight | Stepper motor lifts it |
|---|---|
| 100 g | Yes |
| 200 g | Yes |
| 300 g | Yes |
| 400 g | Yes |
| 500 g | No |

The motor got slower as the weight increased and could not lift 500 g, most likely because of limited torque or power supply.

## Repository layout

```
firmware/    Arduino sketch
hardware/    Block diagram, schematic and layout
docs/        Flow chart, poster and presentation slides
images/      Photos of the finished prototype
```

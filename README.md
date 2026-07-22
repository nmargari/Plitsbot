# Plitsbot

**Fire-fighting Unmanned Ground Vehicle (UGV) with flame detection and a water-based extinguishing system.**

PlitsBot is a 4WD Arduino-based ground vehicle that detects a fire source with three infrared flame sensors, autonomously turns toward it, approaches it while measuring distance with an ultrasonic sensor, and extinguishes it by spraying water from a mini submersible pump whose hose is mounted on a servo.

The system was fully simulated in [Autodesk Tinkercad](https://www.tinkercad.com/) and also built as a physical prototype.

---

## Behaviour

| State | Description |
|---|---|
| **Idle** | The vehicle stands still and monitors the three flame sensors (left, center, right). |
| **Align** | When a side sensor detects a flame, the vehicle performs a tank turn toward that side until the center sensor sees the flame. |
| **Approach** | The vehicle drives straight forward while continuously measuring distance with the HC-SR04. |
| **Extinguish** | At ≤ 50 cm it stops, starts the pump and sweeps the hose left–right (60°–120°) until the center sensor no longer detects flame. Then the pump stops, the hose re-centers and the vehicle returns to idle. |

If the center sensor loses the flame during the approach, the vehicle stops and returns to idle so it can re-align on the next loop pass.

---

## Hardware

| Component | Qty | Key characteristics |
|---|---|---|
| Arduino UNO R4 WiFi | 1 | 48 MHz Arm Cortex-M4, 14 digital I/O (6 PWM), 5V logic |
| HC-SR04 ultrasonic sensor | 1 | 2–400 cm range, 5V, ~15 mA |
| MG996R servo motor | 1 | 0–180°, 4.8–7.2V |
| IR flame sensor (LM393) | 3 | 760–1100 nm, active-LOW digital output, ~60° FOV |
| DC gear motor (TT) | 4 | 3–6V, ~1:48 ratio, ~150–200 mA |
| L293D H-bridge IC | 3 | Dual H-bridge, 600 mA/channel, integrated flyback diodes |
| Mini submersible water pump | 1 | 3–5V DC, ~180 mA |
| Ceramic capacitor 100 nF (104) | 3 | Decoupling across VCC2–GND of each L293D |
| Electrolytic capacitor | 1 | 470 µF in simulation, 1000 µF recommended for the real build |
| 2 × 18650 Li-ion holder | 1 | Motor/power rail (VCC2) |
| 9V battery | 1 | Arduino supply, with switch |
| Breadboard, wires, chassis, wheels, water tank, spray system | 1 set | Mechanical/electrical assembly |

### Power architecture

Two distinct power layers sharing a **single common ground network**:

- **5V logic layer** — Arduino, HC-SR04, servo, flame sensors, VCC1 of the L293D chips.
- **6V motor layer** — battery pack feeding VCC2 of the three L293D chips.

### Interface

Three L293D chips: the first two are driven **in parallel** by the same Arduino signals (chip #1 for the front wheels, chip #2 for the rear wheels), so 4 pins control all 4 motors in a tank-drive configuration. The third chip drives the water pump as a simple on/off switch (OUT1 to pump +, pump − to common GND, EN1,2 tied permanently to 5V).

---

## Pinout

| Pin | Connection | Function |
|---|---|---|
| D2 | IN1 – 3rd L293D | Water pump control (on/off) |
| D3 | Servo signal | Hose sweep |
| D4 | IN4 – 1st & 2nd L293D | Right motors, (−) direction |
| D5 | IN3 – 1st & 2nd L293D | Right motors, (+) direction |
| D6 | IN2 – 1st & 2nd L293D | Left motors, (−) direction |
| D7 | IN1 – 1st & 2nd L293D | Left motors, (+) direction |
| D8 | Flame sensor DOUT | Center flame sensor |
| D9 | EN3,4 – 1st & 2nd L293D | Right side enable (held HIGH) |
| D10 | EN1,2 – 1st & 2nd L293D | Left side enable (held HIGH) |
| D11 | HC-SR04 Echo | Distance pulse input |
| D12 | HC-SR04 Trig | Trigger pulse output |
| D13 | Flame sensor DOUT | Left flame sensor |
| A5 | Flame sensor DOUT | Right flame sensor (used as digital input) |

---

## Software

Written in Arduino C/C++, organised as a finite behaviour loop (idle → align → approach → extinguish).

**Dependencies:** `Servo.h` (standard Arduino library).

### Main code structures

- `flameAt(sensorPin)` — reads one flame sensor and returns `true` on detection. Sensor polarity is isolated in the `FLAME_ACTIVE` constant, so switching to an active-HIGH sensor requires changing a single line.
- `readDistanceCm()` — emits the 10 µs TRIG pulse, reads ECHO with `pulseIn()` (25 ms time-out so the loop never freezes), returns distance in cm (µs / 58). A time-out is mapped to maximum range.
- `moveForward()` / `stopMotors()` / `turnLeft()` / `turnRight()` — drive functions for the two parallel motor L293Ds; turns are in place (tank turn).
- `setPump(state)` — pump on/off via the third L293D (`HIGH` = running).
- `extinguishFire()` — runs the pump and sweeps the hose between 60° and 120° while the center sensor still detects flame, then stops the pump and re-centers the hose.
- `setup()` / `loop()` — standard Arduino entry points.

### Key constants

```cpp
const int FLAME_ACTIVE = LOW;   // sensor level meaning "flame"
const int STOP_DIST_CM = 50;    // extinguishing distance in cm
const int SERVO_CENTER = 90;    // hose pointing straight ahead
const int SWEEP_LEFT   = 120;   // hose sweep left limit
const int SWEEP_RIGHT  = 60;    // hose sweep right limit
const int SWEEP_DELAY  = 300;   // ms between sweep end-points
```

---

## Usage

1. Wire the circuit according to the pinout table above (or open the Tinkercad simulation).
2. Open `plitsbot.ino` in the Arduino IDE.
3. Install/verify the **Servo** library.
4. Select the **Arduino UNO R4 WiFi** board and the correct port, then upload.
5. Power the motor layer from the battery pack and place the pump in the water tank.

---

## Notes & findings

- **Inverted pump logic:** during the first pump integration, the pump ran on `LOW` and stopped on `HIGH`. The cause was not the code but an incorrect ground connection of the pump; after fixing the GND connection the expected logic (`HIGH` = running) was restored. Inverted behaviour here signals a grounding error, not a software bug.
- **Flame sensor polarity:** the LM393 modules are active-LOW (`LOW` = flame). Verified experimentally and captured in `FLAME_ACTIVE`.
- **Connection verification:** all nets were checked with the Tinkercad "click a node to highlight the whole network" method, especially the unified GND network and the separation of the 5V and 6V rails.
- **Simulator artifact:** electrolytic capacitor values above 470 µF caused a Tinkercad simulator artifact where the inrush charging current stopped the motors. 470 µF was therefore used in simulation; **1000 µF is recommended for the real build**.
- **Flame sensors in simulation:** Tinkercad does not provide flame sensor components, so push buttons were used in their place.

---

## References

1. Arduino, *Arduino UNO R4 WiFi – Product Documentation.* https://docs.arduino.cc/resources/datasheets/ABX00087-datasheet.pdf
2. Texas Instruments, *L293x Quadruple Half-H Drivers*, Datasheet SLRS008D, 2016. https://www.ti.com/lit/ds/symlink/l293d.pdf
3. ElecFreaks, *HC-SR04 Ultrasonic Ranging Module – Datasheet.* https://cdn.sparkfun.com/datasheets/Sensors/Proximity/HCSR04.pdf
4. Handson Technology, *MG996R Metal Gear Servo Motor – Datasheet.* https://www.handsontec.com/dataspecs/motor_fan/MG996R.pdf
5. GRobotronics, *Mini Submersible Water Pump 3–5V DC.* https://grobotronics.com/
6. WaveShare, *Flame Sensor*, Datasheet. https://files.waveshare.com/upload/4/44/Flame-Sensor-UserManual.pdf
7. Autodesk, *Tinkercad – Circuits.* https://www.tinkercad.com/

---

<img width="1600" height="1200" alt="1" src="https://github.com/user-attachments/assets/05453083-3136-4c96-a068-673ea899a958" />
<img width="1600" height="1200" alt="3" src="https://github.com/user-attachments/assets/b6627604-747b-430c-b8fd-b5d2bc6bc4f5" />
<img width="1200" height="1600" alt="2" src="https://github.com/user-attachments/assets/76e25ae5-6d05-4a34-ade9-2f6372745233" />
<img width="1200" height="1600" alt="4" src="https://github.com/user-attachments/assets/38770a1d-8052-4e88-8f06-1c14853eda64" />
<img width="1200" height="1600" alt="5" src="https://github.com/user-attachments/assets/d3a6fd5d-56d4-405a-9105-ce6f0b4cf2df" />
<img width="1200" height="1600" alt="7" src="https://github.com/user-attachments/assets/24dfe507-e2fb-4dcd-9a26-051d56463a9d" />

---

## Author

**Nikolaos Margaritis** — Reg. No. 8096691
University of West Attica, Department of Industrial Design and Production Engineering
Course: *Study and Development of an Unmanned System*, 2026

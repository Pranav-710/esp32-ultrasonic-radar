<p align="center">
  <img src="assets/radar.svg" alt="ESP32 Ultrasonic Radar — animated illustrative sweep" width="100%">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/ESP32-E7352C?style=flat-square&logo=espressif&logoColor=white" alt="ESP32">
  <img src="https://img.shields.io/badge/Arduino-C%2B%2B-00979D?style=flat-square&logo=arduino&logoColor=white" alt="Arduino C++">
  <img src="https://img.shields.io/badge/Display-SH1106-0D8E9B?style=flat-square" alt="SH1106">
  <img src="https://img.shields.io/badge/Sensing-Ultrasonic-178C6C?style=flat-square" alt="Ultrasonic sensing">
</p>

# ESP32 Ultrasonic Radar

I built this small radar-style scanner to explore how distance sensing, servo control and data visualization can work together on a single microcontroller.

An ultrasonic sensor mounted on a servo sweeps from 20° to 160°. The ESP32 measures the distance at each commanded angle, plots detected objects on a 128 × 64 OLED display, and reports the nearest obstacle to the Serial Monitor at the end of each sweep.

It's a sonar-based scanner, rather than an RF radar or a LiDAR. The idea is to turn raw sensor readings into a simple spatial representation — a useful first step toward obstacle perception in mobile robotics.

**[Firmware](firmware/UltrasonicRadar/UltrasonicRadar.ino) · [Wiring](#hardware-and-wiring) · [Interactive simulation](demo/index.html)**

## What it does

| Function | Implementation |
| --- | --- |
| Angular scanning | Servo moves 20° → 160° → 20°, in 1° command increments |
| Ranging | Ultrasonic echo pulse duration converted to integer centimetres |
| Memory | Last distance measurement stored for each angle in `seen[181]` |
| OLED visualization | Two distance rings, a rotating scan line and detection dots |
| Nearest object | Minimum valid distance reported after each directional sweep |
| Display limit | Readings greater than zero and strictly below 50 cm |

## Hardware and wiring

The original sketch uses an ESP32, a positional hobby servo, a TRIG/ECHO ultrasonic module (e.g. HC-SR04) and an I²C SH1106 128 × 64 OLED.

| Module | Signal | ESP32 connection |
| --- | --- | --- |
| Servo | Signal / orange | GPIO 13 |
| Ultrasonic | TRIG | GPIO 15 |
| Ultrasonic | ECHO | GPIO 4 **through a 3.3 V-compatible level shifter if ECHO is 5 V** |
| OLED | SDA | GPIO 21 |
| OLED | SCL | GPIO 22 |
| All modules | GND | Common GND |

The pin table is for the classic ESP32 configuration used by the sketch. Supply each module at its rated voltage; many HC-SR04 boards and small hobby servos use 5 V. For the OLED, check its module's supply rating and ensure its I²C pull-ups use 3.3 V logic.

> **Important:** Do not connect a 5 V ECHO output directly to an ESP32 GPIO. Use suitable level conversion or a resistor divider, and use a regulated servo supply capable of delivering the servo's peak current. Join the supply and ESP32 grounds. See [Adafruit's ultrasonic sensor pinout](https://learn.adafruit.com/ultrasonic-sonar-distance-sensors/pinouts) and the [ESP32 hardware guidelines](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32/schematic-checklist.html).

## How it works

```mermaid
flowchart LR
    A["Set servo angle"] --> B["Send ultrasonic trigger"]
    B --> C["Measure echo pulse"]
    C --> D["Convert to cm"]
    D --> E["Store reading by angle"]
    E --> F["Render OLED"]
    F --> G{"Sweep finished?"}
    G -->|No| A
    G -->|Yes| H["Report nearest obstacle"]
    H --> A
```

### 1. Measure distance

The sensor sends an ultrasonic burst. The returned echo corresponds to the round-trip travel time of the sound:

```
distance = speed_of_sound × echo_duration / 2
distance_cm ≈ echo_duration_us / 58
```

The sketch uses `pulseIn(ECHO, HIGH, 25000)` with a 25 ms timeout. A zero return is treated as a missing detection.

### 2. Scan the surroundings

For each commanded servo angle, the sketch waits 12 ms, reads the sensor and updates the corresponding element in the array. The latest values remain visible until their angles are scanned again.

### 3. Convert polar measurements to OLED coordinates

Using the angle **θ** in radians and measured distance **d** in centimetres:

```cpp
float k = d * 63.0 / RANGE;
float theta = angle * PI / 180;
int x = 64 + k * cos(theta);
int y = k * sin(theta);
```

The origin is at the top centre of the OLED, so positive screen Y points downward. The radius of 63 pixels represents the configured 50 cm display limit.

### 4. Find the nearest obstacle

At the end of each forward or backward sweep, the code searches the stored valid readings and prints the minimum distance and its angle.

Example output (illustrative, not a recorded test):

```text
Nearest: 18 cm at 104°
Nearest: 22 cm at 101°
Nothing in range
```

## Run the project

1. Open the [UltrasonicRadar.ino](firmware/UltrasonicRadar/UltrasonicRadar.ino) sketch in Arduino IDE.
2. Install the ESP32 Arduino board package and select the ESP32 board you are using.
3. Install **ESP32Servo**, **Adafruit SH110X**, and **Adafruit GFX Library** from the Library Manager (accept any required dependencies).
4. Wire the modules, checking voltage compatibility and power requirements before connecting them.
5. Upload the sketch and open Serial Monitor at **115200 baud**. The OLED I²C address is set to `0x3C`.

## Interactive radar preview

The self-contained [browser simulation](demo/index.html) draws a radar scan with synthetic targets, using the same display orientation and angle/range limits. Download the file and open it in a browser; no hardware or server is required. Click the scan field to add a target, alter the speed, and watch the range readings update.

The preview and banner are illustrative only. They are not recorded sensor data and are not included in the ESP32 firmware.

## Limitations and next steps

- Commanded 1° steps are not a measurement of true angular resolution. Servo lag, sensor beam width, target shape and echo timing affect the result.
- The 12 ms delay is the original sketch setting; a real sensor may need longer settling time and spacing between pulses. Check the module datasheet if readings flicker.
- Stored distances are the last samples at each angle, not simultaneous measurements. The scanner is not a safety-rated obstacle avoidance system.
- The project could be extended with noise filtering, angle calibration, a live serial plot, or ROS 2 range data integration.

## Project structure

```text
esp32-ultrasonic-radar/
├── firmware/
│   └── UltrasonicRadar/
│       └── UltrasonicRadar.ino
├── assets/
│   └── radar.svg
├── demo/
│   └── index.html
└── README.md
```

---

**Pranav Singh** · Embedded systems & mobile robotics  
[GitHub profile](https://github.com/Pranav-710)

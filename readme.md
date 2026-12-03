# 🩺 Health-Gated Wearable Gesture Control System (HGGCS)

**Fail-Safe, Vital-Sign-Authorized Wearable Gesture Teleoperation & Wireless Robotic Vehicle Platform Using Dual ESP8266 Nodes**

---

## 📌 Overview

The **Health-Gated Wearable Gesture Control System (HGGCS)** is a cloud-free, locally networked human–machine interface designed for safe robotic teleoperation in assistive mobility, healthcare logistics, industrial inspection, and hazardous environments.

Unlike conventional gesture-controlled robots that blindly execute every hand movement regardless of operator condition, HGGCS couples **real-time physiological monitoring** with **inertial gesture recognition**. A wrist-worn ESP8266 node continuously measures the operator's **heart rate (BPM)** and **blood-oxygen saturation ($\text{SpO}_2$)** via a MAX30102 optical pulse oximeter alongside hand orientation via an MPU6500 6-axis IMU. Motion commands are generated and transmitted over local Wi-Fi (UDP) **only when vital signs are valid and within a configurable safe window**. If the operator's readings leave the safe window, sensor contact is lost, or wireless communication drops, the system defaults immediately to a **fail-safe stop**.

---

## ✨ Key Features

### 💓 Real-Time Physiological Safety Gate

- Continuous optical photoplethysmography (PPG) acquisition using a **MAX30102** sensor (100-sample rolling buffer at 100 Hz with 4-sample averaging)
- Live calculation of **Heart Rate (BPM)** and **$\text{SpO}_2$ (%)** against configurable safety thresholds (default: $\text{SpO}_2 \ge 95\%$, $50 \le \text{HR} \le 200\text{ BPM}$)
- **Fail-safe handling of invalid readings:** Missing finger contact ($\text{IR} < 50{,}000$), motion artifacts, or out-of-range vitals immediately block gesture transmission and issue `stop:0`

### 🖐️ Wearable IMU Gesture Recognition

- Real-time 3-axis accelerometer tilt computation (**Pitch $\theta$** and **Roll $\phi$**) via **MPU6500**
- Built-in **$\pm 20^\circ$ neutral dead zone** to prevent unintended movement from minor hand tremors
- Intuitive 5-state command mapping: **Forward**, **Backward**, **Turn Left**, **Turn Right**, and **Stop**

### 📡 Continuous Wi-Fi UDP Velocity Streaming

- Low-latency local 2.4 GHz Wi-Fi communication using lightweight ASCII datagrams (`mode:speed`) over **UDP Port 1234**
- Continuous velocity command refreshing ensures smooth, uninterrupted motion without fixed-duration timer stutters

### 🛡️ Dual-Layer Fail-Safe & Watchdog Protection

- **Controller-side emergency stop:** Instant `stop:0` override packet upon physiological threshold violation
- **Robot-side communication watchdog:** Automatically halts both motors if no valid UDP datagram arrives within **2,000 ms (2 seconds)**

### 🌐 Browser & Voice Teleoperation Dashboard

- Standalone Python HTTP server (`http://127.0.0.1:8000`) offering an alternative operator console
- Supports on-screen directional controls, **WASD / Arrow keys**, **Spacebar emergency stop**, real-time **PWM speed slider (60–255)**, and **Web Speech API voice commands**

---

## 🏗️ System Architecture

```text
┌─────────────────────────────────────────┐          ┌─────────────────────────────────────────┐
│    WEARABLE CONTROLLER (ESP8266 #1)     │          │       ROBOT VEHICLE (ESP8266 #2)        │
│                                         │          │                                         │
│  ┌──────────────┐    ┌───────────────┐  │          │  ┌───────────────────────────────────┐  │
│  │   MAX30102   │    │    MPU6500    │  │          │  │          NodeMCU ESP8266          │  │
│  │  HR + SpO2   │    │  6-Axis IMU   │  │          │  │  • UDP Listener (Port 1234)       │  │
│  └──────┬───────┘    └───────┬───────┘  │          │  │  • Command Parser ("mode:speed")  │  │
│         │                    │          │          │  │  • 2000 ms Link-Loss Watchdog     │  │
│         └─────────┬──────────┘          │          │  └─────────────────┬─────────────────┘  │
│                   ▼                     │          │                    │ IN1–IN4, ENA/ENB   │
│  ┌───────────────────────────────────┐  │  Wi-Fi   │                    ▼                    │
│  │          NodeMCU ESP8266          │  │   UDP    │  ┌───────────────────────────────────┐  │
│  │  1. Evaluate Vital Signs          │──┼─────────►│  │       L298N Dual H-Bridge         │  │
│  │  2. Physiological Safety Gate     │  │Port 1234 │  └─────────────────┬─────────────────┘  │
│  │  3. Classify Hand Pitch / Roll    │  │          │                    │ OUT1–OUT4          │
│  └───────────────────────────────────┘  │          │                    ▼                    │
└─────────────────────────────────────────┘          │  ┌───────────────────────────────────┐  │
                    ▲                                │  │    Left & Right DC Gear Motors    │  │
                    │                                │  │    (Differential-Drive Chassis)   │  │
┌───────────────────┴─────────────────────┐          │  └───────────────────────────────────┘  │
│   OPTIONAL PC TELEOPERATION DASHBOARD   │          └─────────────────────────────────────────┘
│  Python 3 HTTP Server (localhost:8000)  │
│  • Web UI • Keyboard • Voice Control    │
└─────────────────────────────────────────┘
```

---

## 📂 Project Structure

```text
Health-Gated-Gesture-Control-System/
│
├── car/
│   └── car.ino                            # Robot vehicle firmware (UDP receiver, L298N drive, 2s watchdog)
│
├── gyro/
│   └── gyro.ino                           # Wearable controller firmware (MAX30102 + MPU6500 + health gate)
│
├── robot_dashboard_velocity_loop.py       # Python browser/keyboard/voice teleoperation dashboard
├── .gitignore                             # Git ignore rules for Arduino builds & Python caches
├── LICENSE                                # MIT License
└── README.md                              # Project documentation
```

---

## 🛠️ Hardware & Tech Stack

| Subsystem             | Component / Technology                                     | Specifications & Role                                         |
| :-------------------- | :--------------------------------------------------------- | :------------------------------------------------------------ |
| **Microcontrollers**  | 2× NodeMCU ESP8266 (ESP-12E)                               | 2.4 GHz Wi-Fi SoC for wearable controller & robot platform    |
| **Pulse Oximeter**    | MAX30102 Optical Sensor                                    | Red/IR PPG sensing for Heart Rate & $\text{SpO}_2$ (`0x57`)   |
| **Inertial Sensor**   | MPU6500 / MPU-6050 6-Axis IMU                              | 3-axis accelerometer & gyroscope for pitch/roll tilt (`0x68`) |
| **Motor Driver**      | L298N Dual H-Bridge                                        | Differential-drive PWM speed & polarity control               |
| **Actuators & Power** | 2× DC Gear Motors, 18650 Li-ion Pack, DC-DC Buck Converter | 2WD chassis drive; 5 V regulated logic supply                 |
| **Embedded Firmware** | Arduino C++ (ESP8266 Core)                                 | `ESP8266WiFi`, `WiFiUdp`, `Wire`, `SparkFun MAX3010x`         |
| **Web Dashboard**     | Python 3, HTML5, CSS3, JavaScript                          | `ThreadingHTTPServer`, `socket` (UDP), Web Speech API         |

---

## 🔌 Wiring & Pin Configuration

### 1. Wearable Controller Node (`gyro/gyro.ino`)

| Sensor Module | Pin           | NodeMCU ESP8266 Pin | Notes                               |
| :------------ | :------------ | :------------------ | :---------------------------------- |
| **MAX30102**  | `SDA`         | `D2` (GPIO4)        | Hardware $\text{I}^2\text{C}$ Data  |
| **MAX30102**  | `SCL`         | `D1` (GPIO5)        | Hardware $\text{I}^2\text{C}$ Clock |
| **MAX30102**  | `VIN` / `GND` | `3V3` / `GND`       | 3.3 V Power Supply                  |
| **MPU6500**   | `SDA`         | `D6` (GPIO12)       | Software $\text{I}^2\text{C}$ Data  |
| **MPU6500**   | `SCL`         | `D5` (GPIO14)       | Software $\text{I}^2\text{C}$ Clock |
| **MPU6500**   | `VCC` / `GND` | `3V3` / `GND`       | 3.3 V Power Supply                  |

### 2. Robot Vehicle Node (`car/car.ino`)

| L298N Pin | NodeMCU ESP8266 Pin | Function                                    |
| :-------- | :------------------ | :------------------------------------------ |
| `IN1`     | `D1` (GPIO5)        | Right Motor Direction A                     |
| `IN2`     | `D2` (GPIO4)        | Right Motor Direction B                     |
| `ENA`     | `D5` (GPIO14)       | Right Motor PWM Speed                       |
| `IN3`     | `D6` (GPIO12)       | Left Motor Direction A                      |
| `IN4`     | `D7` (GPIO13)       | Left Motor Direction B                      |
| `ENB`     | `D0` (GPIO16)       | Left Motor PWM Speed                        |
| `GND`     | `GND`               | Common Ground with Battery & Buck Converter |

---

## 🔄 Operational Workflow & UDP Protocol

1. **Initialization:** Both ESP8266 nodes join the local 2.4 GHz Wi-Fi network. The robot initializes all motor pins to `LOW` and listens on **UDP Port 1234**.
2. **Vital-Sign Evaluation:** The wearable node acquires 100 PPG samples from the MAX30102 and computes Heart Rate and $\text{SpO}_2$.
3. **Safety Gate Check:**
   - **Gate Open (`Health: GOOD`):** Valid reading with $\text{SpO}_2 \ge 95\%$ and $50 \le \text{HR} \le 200\text{ BPM}$. Hand tilt is decoded and streamed over UDP.
   - **Gate Closed (`Health: NOT GOOD` / No Finger):** Gesture input is suppressed and `stop:0` is transmitted immediately.
4. **Gesture-to-Command Mapping ($\pm 20^\circ$ Dead Zone):**

| Operator Hand Gesture | Condition                                                                 | UDP Payload (`mode:speed`) | Robot Motion                      |
| :-------------------- | :------------------------------------------------------------------------ | :------------------------- | :-------------------------------- |
| **Roll Forward**      | $\phi > +20^\circ$                                                        | `normal:180`               | Drive Forward (PWM 180)           |
| **Roll Backward**     | $\phi < -20^\circ$                                                        | `normal:-180`              | Drive Backward (PWM 180)          |
| **Tilt Left**         | $\theta > +20^\circ$                                                      | `left:150`                 | Differential Spin Left (PWM 150)  |
| **Tilt Right**        | $\theta < -20^\circ$                                                      | `right:150`                | Differential Spin Right (PWM 150) |
| **Neutral / Flat**    | $\vert{}\theta\vert{} \le 20^\circ \land \vert{}\phi\vert{} \le 20^\circ$ | `stop:0`                   | Halt Both Motors                  |

---

## 🚀 Getting Started

### Prerequisites

- **Arduino IDE** with **ESP8266 Board Support Package** installed
- **SparkFun MAX3010x Pulse and Proximity Sensor Library** (via Arduino Library Manager)
- **Python 3.8+** (for the optional PC teleoperation dashboard; uses standard library modules only)

### Step 1: Flash the Robot Vehicle (`car/car.ino`)

1. Open `car/car.ino` in Arduino IDE.
2. Update `ssid` and `password` with your local 2.4 GHz Wi-Fi hotspot credentials.
3. Select **NodeMCU 1.0 (ESP-12E Module)** and upload the sketch.
4. Open the Serial Monitor at **115200 baud** and note the printed **Robot IP address** (e.g., `192.168.137.104`).

### Step 2: Flash the Wearable Controller (`gyro/gyro.ino`)

1. Open `gyro/gyro.ino` in Arduino IDE.
2. Update `ssid`, `password`, and `IPAddress robotIP(...)` to match your robot's IP address.
3. Upload the sketch to the wearable NodeMCU ESP8266 and monitor telemetry at **115200 baud**.

### Step 3: Run the Optional Web Dashboard

1. Update `ROBOT_IP` in `robot_dashboard_velocity_loop.py` if needed.
2. Launch the server from your terminal:
   ```bash
   python robot_dashboard_velocity_loop.py
   ```
3. Open **`http://localhost:8000`** in Chrome or Edge to control the robot via buttons, keyboard (`W/A/S/D`, Arrow keys, `SPACE`), or voice commands.

---

## ⚠️ Safety Disclaimer

The heart-rate and $\text{SpO}_2$ thresholds implemented in this firmware are **engineering test parameters** for demonstrating a physiological control interlock. This prototype is **not a certified medical or diagnostic device** and should not be used for clinical decision-making.

---

## 👨‍💻 Developed By

- **Saikat Kr De** (`24BRS1159`) — B.Tech CSE (AI & Robotics), Vellore Institute of Technology, Chennai
- **Dibyadipan Bhattacharya** (`24BRS1223`) — B.Tech CSE (AI & Robotics), Vellore Institute of Technology, Chennai
- **Projit Maity** (`24BRS1218`) — B.Tech CSE (AI & Robotics), Vellore Institute of Technology, Chennai

---

## 📄 License

This project is licensed under the **MIT License** — see the [LICENSE](LICENSE) file for details.

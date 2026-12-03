# 🏥 Health-Gated Wearable Gesture Control System (HGGCS)
   
Secure, Physiological-Interlock Robot Teleoperation and Wearable Gesture Control System

## 📌 Overview
The Health-Gated Gesture Control System (HGGCS) is a novel wearable human–machine interface designed for the safe, wireless teleoperation of mobile robots. Unlike standard gesture controllers, HGGCS introduces a **physiological interlock**: the operator’s own heart rate and blood-oxygen saturation (SpO₂) are measured in real-time, and hand-tilt gestures are only authorized to move the robot if the operator is in a safe physiological state.

Built using dual ESP8266 Wi-Fi nodes, this low-cost, cloud-free, and locally networked system ensures that a tired, hypoxic, or unwell operator cannot accidentally send unsafe commands to a robotic vehicle.

## ✨ Key Features
🔍 **Physiological Safety Gate**
- Real-time monitoring of SpO₂ and Heart Rate via a wearable optical sensor.
- Configurable safe window (e.g., SpO₂ ≥ 95% and 50–160 BPM).
- Invalid, missing, or out-of-range sensor data automatically triggers a fail-safe STOP command.

🛡️ **Fail-Safe Communication Architecture**
- Continuous UDP velocity command streaming (commands sent every 100 ms).
- Automated 2-second communication-loss watchdog on the robot chassis.
- Zero reliance on cloud servers or external databases (100% edge-processed).

📊 **Precision Gesture Control**
- 6-axis IMU (MPU-6050) for pitch and roll hand-tilt mapping.
- Configurable dead-zones (±20°) to prevent involuntary tremors from moving the robot.
- Smooth, continuous motion mapping (forward, backward, left-spin, right-spin).

📑 **Alternative Dashboard Teleoperation**
- Browser-based UI dashboard built with Python/HTML/JS.
- Supports keyboard controls (W/A/S/D), on-screen buttons, and a speed slider.
- Integrated Voice Control API for hands-free operation.

## 🏗️ System Architecture

┌──────────────────────────┐
│ Wearable ESP8266 Node #1 │ (Wrist Controller)
└────────────┬─────────────┘
             │ I²C Bus (Shared)
 ┌───────────┼───────────┐
 ▼                       ▼
MAX30102               MPU-6050
(Pulse Oximeter)       (6-axis IMU)
             │
             ▼ (UDP Wi-Fi Stream - 10Hz)
┌──────────────────────────┐
│  Robot ESP8266 Node #2   │ (Vehicle Platform)
└────────────┬─────────────┘
             │
             ▼
      L298N Motor Driver
      & Dual DC Gear Motors

## 📂 Project Structure
```text
hggcs_workspace/
│
├── controller/
│   └── gyro.ino                 # Wearable gesture & health gate firmware
│
├── robot/
│   └── car.ino                  # Robot motor driver & UDP watchdog firmware
│
├── dashboard/
│   └── robot_dashboard_velocity_loop.py # PC-based optional UI & Voice controller
│
├── .gitignore
├── LICENSE
└── README.md
```

## 🛠️ Tech Stack

| Category        | Technologies                          |
| --------------- | ------------------------------------- |
| Microcontroller | NodeMCU ESP8266 (ESP-12E)             |
| Sensors         | MAX30102 (SpO2/HR), MPU-6050/6500     |
| Actuators       | L298N Dual H-Bridge, DC Gear Motors   |
| Networking      | 2.4 GHz Wi-Fi, UDP Datagrams          |
| Languages       | Arduino C/C++, Python 3, HTML/JS/CSS  |
| Dashboard       | Python `http.server`, Web Speech API  |

## 🔄 Workflow
1. **Sensing:** Controller acquires 100-sample PPG windows and 14-byte IMU burst reads.
2. **Evaluation:** Controller calculates HR and SpO2. If outside the safe window, gestures are blocked and a STOP is sent.
3. **Classification:** If health is OK, hand pitch and roll are classified into direction/speed vectors.
4. **Transmission:** Command (e.g., `normal:180` or `left:150`) is sent via UDP every 100 ms.
5. **Execution:** Robot parses the packet, updates the L298N motor driver, and resets its watchdog timer.

## 👨‍💻 Developed By
- **Saikat Kr De** (B.Tech CSE - AI & Robotics, VIT Chennai)
- **Dibyadipan Bhattacharya** (B.Tech CSE - AI & Robotics, VIT Chennai)
- **Projit Maity** (B.Tech CSE - AI & Robotics, VIT Chennai)

📄 **License**
Licensed under the MIT License. See `LICENSE` for more information.
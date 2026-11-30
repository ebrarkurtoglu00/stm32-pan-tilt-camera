# STM32-Based Pan-Tilt Camera System with HMI Control

> Graduation project – Mechatronics Engineering, Erciyes University (2026)

A camera platform with two servo axes (pan & tilt). A **Nextion touch display** sends commands over **UART** to an **STM32F103C8T6**, which drives the servos with **PWM**. An **ESP32-CAM** streams live video over Wi-Fi.

![System photo](docs/images/setup.jpg)

https://www.youtube.com/watch?v=rAPL9Kkxx7E 

## ✨ Features

- Touch control panel designed in Nextion Editor
- HMI → STM32 commands over UART (115200 baud, interrupt-based)
- Servo control with hardware PWM (STM32 TIM2, 50 Hz)
- Live MJPEG video stream from the ESP32-CAM, viewable in any browser
- 3D-printed HMI enclosure designed in SolidWorks

> **Note:** The STM32 firmware in this repository implements the tilt axis (U/D buttons). Pan-axis (L/R) control will be added in a future update.

## 🧩 System Architecture

```mermaid
flowchart LR
    HMI[Nextion HMI<br/>touch panel] -- "UART 115200" --> STM[STM32F103C8T6]
    STM -- "PWM 50 Hz" --> SERVO[SG90 servos]
    SERVO --- CAM[ESP32-CAM]
    CAM -- "Wi-Fi MJPEG stream" --> PC[Browser]
```

## 🔩 Hardware

| Component | Purpose |
|---|---|
| STM32F103C8T6 (Blue Pill) | Main controller |
| Nextion touch display | User interface |
| ESP32-CAM (AI-Thinker) | Wi-Fi video stream |
| 2 × SG90 servo | Pan & tilt axes |
| 3D-printed parts | HMI enclosure and camera gimbal |

## ⚙️ Firmware Details

### STM32 (`firmware/stm32`)

| Setting | Value |
|---|---|
| System clock | 72 MHz (HSE + PLL ×9) |
| Servo PWM | TIM2 CH1, 1 µs tick, 20 ms period (50 Hz) |
| Pulse width | 1000–2000 µs mapped to 0–180° |
| UART | USART1, 115200 baud, 8N1, RX interrupt |
| Status LED | PC13 toggles on every received command |

**Command protocol** (1 byte over UART):

| Byte | Action |
|---|---|
| `u` | Increase angle by 10° (max 180°) |
| `d` | Decrease angle by 10° (min 0°) |

The servo starts at 90°. After each command the STM32 sends the current angle back over UART.

### ESP32-CAM (`firmware/esp32-cam`)

- AI-Thinker board, 320×240 (QVGA) JPEG frames
- `/` → simple web page, `/stream` → MJPEG video stream
- Prints its IP address on the serial monitor (115200 baud)

## 🛠️ Mechanical Design

- **HMI enclosure** (front and back): designed by me in SolidWorks, STL files in `cad/`
- **Camera gimbal:** based on a community SG90 / ESP32-CAM gimbal model found online (STL not included)

![Gimbal](docs/images/gimbal-render.png)

## 📁 Repository Structure

```
├── firmware/stm32/      # STM32CubeIDE project (Core/, .ioc)
├── firmware/esp32-cam/  # ESP32-CAM streaming code (Arduino)
├── hmi/                 # Nextion HMI project file
├── cad/                 # 3D-printable HMI enclosure (STL)
└── docs/images/         # Photos
```

## ▶️ How to Run

1. **STM32:** Open `firmware/stm32` in STM32CubeIDE. The `Drivers/` folder is not included to keep the repository small; generate it from `stmnextion.ioc` (back up `main.c` first, because code generation may overwrite it). Build and flash with an ST-Link.
2. **Nextion HMI:** Open the project in `hmi/` with Nextion Editor and upload it to the display.
3. **ESP32-CAM:** Open `camerakod.ino` in the Arduino IDE, enter your Wi-Fi name and password, select *AI Thinker ESP32-CAM* and upload.
4. Open the serial monitor (115200 baud) to see the IP address, then go to `http://<IP>/stream` in a browser.

## 📚 What I Learned

- Configuring STM32 timers for PWM and interrupt-based UART with the HAL library
- Designing a simple command protocol between an HMI and a microcontroller
- Integrating hardware, firmware and mechanics into one working system, and debugging it during tests

## 🔮 Future Work

- Pan-axis (L/R) control
- Object tracking with OpenCV / YOLO
- Web-based or joystick control

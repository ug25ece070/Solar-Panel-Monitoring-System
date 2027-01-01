# Solar Panel Cleaning & Performance Monitoring System

An Arduino-based system for monitoring solar panel performance and implementing an automated cleaning mechanism using sensor-based detection and servo motor control.

## Overview

Dust and dirt accumulation on solar panel surfaces can affect their energy generation performance.

This system combines light intensity monitoring and electrical parameter measurement to evaluate solar panel operating conditions. It uses sensor readings and calibrated reference values to identify potential performance drops.

When both light intensity and electrical power fall below their configured reference thresholds, the system activates a servo-operated wiper mechanism to attempt cleaning the panel.

Following the cleaning operation, the system rechecks the measurements to evaluate the change in performance.

## Key Features

- Real-time light intensity monitoring.
- Voltage, current and power measurement.
- Initial sensor calibration.
- Performance monitoring using reference thresholds.
- Automatic cleaning mechanism using a servo motor.
- Post-cleaning performance verification.
- LCD-based monitoring and status display.

## Hardware Components

| Component | Function |
|---|---|
| Arduino Uno R3 | Main controller |
| BH1750 | Light intensity measurement |
| INA219 | Voltage, current and power measurement |
| 16×2 I2C LCD | Display interface |
| SG90 Servo Motor | Wiper movement |
| 6V, 3–5W Solar Panel | Energy generation |
| 103Ω External Load | Electrical load |

## Working Principle

1. **Initial Calibration:** Multiple sensor readings are collected during startup to establish reference values.
2. **Performance Monitoring:** The BH1750 measures light intensity, while the INA219 monitors electrical parameters.
3. **Condition Detection:** Current readings are compared against calibrated reference thresholds.
4. **Cleaning Activation:** When both light intensity and electrical power fall below the configured threshold, the servo-operated cleaning mechanism is activated.
5. **Performance Recheck:** The system waits after the cleaning attempt and measures the parameters again.
6. **Status Indication:** If performance remains below the threshold, the system indicates that manual inspection may be required.

## Technologies & Concepts

- Arduino C/C++
- Embedded Systems
- I2C Communication
- Sensor Interfacing
- Servo Motor Control
- Automated Monitoring
- Solar Energy Monitoring

## Future Improvements

- Wireless monitoring using ESP32.
- Web-based performance monitoring dashboard.
- Historical data logging.
- Improved mechanical cleaning mechanism.
- Long-term solar panel performance analysis.

## Developer

**Pratik Solanki**

Electronics and Communication Engineering  
Indian Institute of Information Technology, Surat

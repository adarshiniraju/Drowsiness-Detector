# AI-Based Driver Drowsiness Detection and Alert System

## Overview
The AI-Based Driver Drowsiness Detection and Alert System is a smart safety project designed to reduce accidents caused by driver fatigue. The system continuously monitors the driver’s facial movements using Computer Vision and Artificial Intelligence techniques. If drowsiness is detected, the system immediately stops the robotic vehicle and activates a buzzer alert to improve safety.

This project combines AI, Embedded Systems, IoT, and Robotics into a real-time safety monitoring platform.

---

## Features
- Real-time driver monitoring
- Eye Aspect Ratio (EAR) based drowsiness detection
- ESP32-CAM live video streaming
- Automatic vehicle stop mechanism
- Buzzer alert system
- Facial landmark detection using dlib
- Wireless communication between ESP32-CAM and ESP8266
- Low-cost embedded safety system

---

## Technologies Used
- Python
- OpenCV
- Dlib
- NumPy
- SciPy
- Imutils
- PySerial
- Arduino IDE
- ESP32-CAM
- ESP8266 NodeMCU
- L298N Motor Driver

---

## Hardware Components
- ESP32-CAM
- ESP8266 NodeMCU
- L298N Motor Driver
- DC Motors
- Robotic Chassis
- Buzzer
- Lithium-ion Battery Pack
- Jumper Wires

---

## Working Principle
1. The ESP32-CAM captures live video of the driver.
2. Video frames are processed using Python and OpenCV.
3. Facial landmarks are detected using dlib’s 68-point predictor.
4. Eye Aspect Ratio (EAR) is calculated continuously.
5. If EAR falls below the threshold for multiple frames, the driver is classified as drowsy.
6. A STOP signal is sent to the ESP8266.
7. The vehicle stops immediately and the buzzer activates.
8. Once the driver becomes alert again, the vehicle resumes movement.

---

## Installation

### Install Python Libraries
```bash
pip install opencv-python
pip install dlib
pip install imutils
pip install scipy
pip install numpy
pip install pyserial

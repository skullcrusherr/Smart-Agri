# Smart Agri IoT System 🌱

## Overview
This project is an end-to-end **Smart Agriculture IoT system** using:
- **Arduino UNO** for sensor acquisition and control
- **NodeMCU (ESP8266)** for cloud connectivity
- **Firebase Realtime Database** for data storage
- **Android App (Kotlin)** for real-time monitoring

The system measures temperature, humidity, soil moisture, controls a water pump, triggers alarms, and visualizes live data on an Android application.

---

## System Architecture

Arduino UNO  --->  NodeMCU (UART)  --->  Firebase RTDB  --->  Android App

- UNO handles sensors, motor, buzzer, LCD
- ESP8266 uploads telemetry & receives commands
- Android app reads live Firebase data

---

## Hardware Components

### Controllers
- Arduino UNO
- NodeMCU ESP8266

### Sensors
- LM35 Temperature Sensor
- DHT22 (Temperature + Humidity)
- Soil Moisture Sensor (Analog)

### Actuators
- DC Water Pump
- L293D Motor Driver
- Buzzer

### Display
- 16x2 LCD with I2C module

### Power & Misc
- External 5–9V supply for motor
- Common GND between UNO & NodeMCU
- Voltage divider (UNO TX → ESP RX)

---

## Pin Configuration (Arduino UNO)

### Sensors
- LM35 OUT → A0
- Soil Sensor OUT → A1
- DHT22 DATA → D2

### LCD (I2C)
- SDA → A4
- SCL → A5

### Actuators
- L293D IN1 → D6
- L293D IN2 → D7
- Buzzer → D8

### UART
- UNO TX → Voltage Divider → ESP RX
- UNO RX ← ESP TX

---

## Voltage Divider (UNO TX → ESP RX)

Required because:
- UNO TX = 5V
- ESP RX = 3.3V tolerant

### Connection
- UNO TX → 1.8kΩ → ESP RX
- ESP RX → 3.3kΩ → GND

---

## NodeMCU Pin Usage

- RX → From voltage divider
- TX → To UNO RX
- VIN → 5V
- GND → Common ground

---

## Software Stack

### Arduino UNO
- Reads sensors
- Applies control logic
- Sends telemetry over Serial
- Receives commands from ESP

### NodeMCU (ESP8266)
- Connects to WiFi
- Parses UNO telemetry
- Pushes JSON to Firebase RTDB
- Sends control commands back

### Firebase
- Realtime Database
- JSON tree:
  /telemetry/
    temperature_lm
    temperature_dht
    humidity
    soil
    pump
    alarm

### Android App
- Kotlin (XML-based UI)
- Firebase Database SDK
- Live data listener
- Real-time UI updates

---

## Data Fields Explained

| Key | Meaning |
|----|-------|
| LM | LM35 temperature (°C) |
| DT | DHT temperature (°C) |
| H | Humidity (%) |
| SOIL | Soil moisture (0–1023) |
| PUMP | Pump state |
| ALARM | Buzzer state |
| AUTO | Auto mode |

---

## GitHub Repository Structure

smart-agri/
├── arduino/
│   ├── agri_arduino.ino
│   └── agri_nodemcu.ino
├── android/
│   └── SmartAgriApp/
├── docs/
│   └── README.md
└── assets/


## Author Namith N
Smart Agri Project  
Built with ❤️ using Arduino, ESP8266, Firebase, and Android

# 🌊 WAVESHIELD – ESP8266 Wi-Fi Security Monitoring Tool

**WAVESHIELD** is an ESP8266-based Wi-Fi security monitoring project developed using a NodeMCU ESP8266 board, a 0.96-inch OLED display, and two nRF24L01 modules.

The project provides a compact interface for observing nearby Wi-Fi networks, monitoring selected network signal strength, identifying deauthentication and disassociation frame activity, and checking nRF24L01 module communication.

It features an animated startup screen and a button-controlled menu system for accessing different monitoring functions.

## 🎯 Project Objectives

- Develop a portable Wi-Fi monitoring tool using ESP8266.
- Display nearby wireless network information.
- Observe deauthentication and disassociation frame activity.
- Monitor Wi-Fi signal strength in real time.
- Display monitoring information through an OLED interface.
- Check communication with connected nRF24L01 modules.

## ✨ Features

### 1. Wi-Fi Scanner
- Scans nearby Wi-Fi networks.
- Displays network SSID.
- Shows signal strength (RSSI).
- Displays Wi-Fi channel information.
- Shows the network BSSID/MAC address.
- Allows navigation through detected networks.

### 2. Passive Deauthentication Detector
- Allows manual Wi-Fi channel selection from 1 to 13.
- Uses ESP8266 promiscuous mode for passive frame observation.
- Counts observed deauthentication frames.
- Counts observed disassociation frames.
- Tracks management-frame activity.
- Displays activity levels as LOW, MEDIUM, or HIGH.
- Shows a scrolling activity graph based on observations during 250 ms intervals.

**Note:** This is an experimental frame-activity monitor. It does not independently confirm an attack, identify an attacker, or attribute the observed frames to a specific device.

### 3. Wi-Fi Signal Monitor
- Allows selection of a detected Wi-Fi network.
- Repeatedly scans for the selected network.
- Displays live RSSI values in dBm.
- Displays the current Wi-Fi channel.
- Plots signal-strength readings using a scrolling graph.

### 4. nRF24L01 Module Checker
- Checks communication with two connected nRF24L01 modules.
- Displays the status of each module.
- Shows whether the module initialization succeeds.

### 5. System Information
Displays project and developer information:
- Project name: WAVESHIELD
- Developer: AKASH M
- Cybersecurity Enthusiast
- IoT Security Researcher

### 6. Animated OLED Interface
- Animated wave introduction.
- Shield drawing animation.
- WAVESHIELD title animation.
- Startup loading animation.
- Button-controlled navigation menu.

## 🛠️ Hardware Requirements

| Component | Quantity |
|---|---:|
| NodeMCU ESP8266 | 1 |
| 0.96-inch OLED Display (SSD1306, I2C) | 1 |
| nRF24L01 Module | 2 |
| Push Buttons | 3 |
| Jumper Wires | As required |
| Breadboard | 1 |

## 🔌 Pin Connections

### OLED Display – SSD1306

| OLED Pin | NodeMCU Pin | GPIO |
|---|---|---|
| VCC | 3V3 | 3.3V |
| GND | GND | GND |
| SDA | D2 | GPIO4 |
| SCL | D1 | GPIO5 |

OLED I2C address: `0x3C`

### Push Buttons

| Button | NodeMCU Pin | GPIO |
|---|---|---|
| UP | D0 | GPIO16 |
| DOWN | D3 | GPIO0 |
| SELECT | D4 | GPIO2 |

### nRF24L01 Module Connections

Both modules use the ESP8266 hardware SPI interface.

| nRF24L01 Pin | NodeMCU Connection |
|---|---|
| CE (Both Modules) | D8 / GPIO15 |
| CSN – Module 1 | TX / GPIO1 |
| CSN – Module 2 | RX / GPIO3 |
| SCK | D5 / GPIO14 |
| MISO | D6 / GPIO12 |
| MOSI | D7 / GPIO13 |
| VCC | 3.3V |
| GND | GND |

**Hardware note:** GPIO1 and GPIO3 are UART pins, so using them for chip-select can interfere with serial communication and uploading firmware. Both nRF modules also share the CE pin. Verify the wiring and power requirements before operating the hardware.

## 💻 Software Requirements

- Arduino IDE
- ESP8266 Board Package
- ESP8266WiFi Library
- RF24 Library
- Adafruit GFX Library
- Adafruit SSD1306 Library
- SPI Library
- Wire Library

## ⚙️ Installation and Setup

1. Install the Arduino IDE.
2. Install the ESP8266 board package.
3. Select the NodeMCU 1.0 (ESP-12E Module) board.
4. Install the required libraries.
5. Connect the OLED display, buttons, and nRF24L01 modules.
6. Open the WAVESHIELD `.ino` source file.
7. Select the appropriate COM port.
8. Compile and upload the firmware.
9. Restart the NodeMCU to launch WAVESHIELD.

## 📦 Generating the Firmware BIN File

To generate a firmware `.bin` file for web-based flashing:

1. Open the project in Arduino IDE.
2. Select the NodeMCU ESP8266 board.
3. Configure the appropriate flash settings.
4. Compile the project.
5. Navigate to **Sketch → Export Compiled Binary**.
6. Locate the generated `.bin` file in the project folder.
7. Use the firmware file with a compatible ESP8266 web flasher.

Make sure the firmware is compiled for the correct ESP8266 board and flash configuration.

## 🔍 Working Principle

WAVESHIELD operates through a menu-driven interface displayed on the OLED screen.

After startup, the ESP8266 runs an animated introduction and initializes the display and SPI interface. The user can navigate between the available functions using three push buttons.

The Wi-Fi scanner and signal monitor use ESP8266 Wi-Fi scanning functions. The passive deauthentication detector uses promiscuous mode to observe wireless frame activity on a manually selected channel. The nRF24L01 checker initializes each connected module and displays its communication status.

The collected information is presented through text, counters, and graphical representations on the OLED display.

## ⚠️ Technical Notes and Limitations

- The deauthentication detector uses an ESP8266 SDK-specific promiscuous callback buffer layout. Its packet parsing must be validated against the installed ESP8266 Arduino core version.
- Promiscuous monitoring and normal Wi-Fi scanning are separate operating modes.
- Wi-Fi scanning is not continuous packet monitoring.
- Signal readings depend on scan results and environmental conditions.
- The nRF24L01 checker verifies module initialization; it does not perform a complete wireless communication or range test.
- GPIO1 and GPIO3 are UART pins and may cause hardware or upload conflicts.
- The two nRF24L01 modules share the same CE connection in this implementation.

## 🔮 Future Improvements

- Improve packet parsing compatibility across ESP8266 core versions.
- Add more detailed wireless activity analysis.
- Improve OLED graph presentation.
- Add better hardware pin allocation.
- Add additional IoT security monitoring features.
- Improve monitoring reliability and performance.

## 👨‍💻 Developer

**AKASH M**

Cybersecurity Enthusiast | IoT Security Researcher

Interests:
- Cybersecurity
- Wi-Fi Security
- Network Monitoring
- IoT Security
- Embedded Systems

GitHub: Akash-iot

LinkedIn: Akash M

Medium: Akash M

## ⚖️ Disclaimer

WAVESHIELD is an educational and experimental wireless security monitoring project developed for learning, research, and authorized testing.

Use the device only on networks and wireless environments where you have permission to conduct monitoring. Do not use it to disrupt, interfere with, or access networks without authorization.

## ⭐ Acknowledgement

This project was developed as part of an ongoing exploration of embedded systems, wireless networking, and IoT security.

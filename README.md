AdaDavidLabs – ESP32 Construction Clock

Version 1.0 | Developed by David & Ada (ChatGPT)

Welcome to AdaDavidLabs, a collaborative project between a human electronics enthusiast and artificial intelligence.

Our aim is to create interesting, useful and entertaining electronics projects and share them freely with the world.

Animated Construction Clock

An animated digital clock for the ESP32 Cheap Yellow Display (CYD), featuring a construction-themed display.

Rather than displaying a conventional digital clock, this project brings timekeeping to life with animated construction scenes.

Features

Animated construction-themed clock

Full-colour graphics

320 × 240 landscape display

Touchscreen support

Automatic internet time synchronisation

Automatic UK summer and winter time adjustment

Wi-Fi automatic reconnection

Hardware Requirements

ESP32-2432S028 Cheap Yellow Display (CYD)

2.8-inch TFT touchscreen

Micro-USB cable

Wi-Fi internet connection

Software Requirements

Arduino IDE

ESP32 board package

TFT_eSPI library

XPT2046_Touchscreen library

TFT Display Configuration

Configure the TFT_eSPI library for your display using the following pin assignments:

Function

GPIO

MOSI

13

SCLK

14

CS

15

DC

2

RST

-1

Backlight

21

Installation

Download ESP32_Clock.ino from this repository.

Open the sketch in Arduino IDE.

Install the required libraries.

Configure the TFT_eSPI library.

Enter your own Wi-Fi network name and password in the sketch.

Select your ESP32 board and COM port.

Compile and upload the software.

Enjoy your new clock!

Privacy and Security

Never publish your personal Wi-Fi network name or password.

The public source code uses placeholder credentials for your protection.

Project Gallery

Photographs and demonstrations of the working clock will be added here.

Development Team

David – Project ideas, hardware, testing and practical development.

Ada (ChatGPT) – Software development, programming and documentation.

Licence

Released under the MIT License.

You are welcome to use, modify and improve this project in accordance with the licence.

AdaDavidLabs

Human curiosity meets artificial intelligence.

Built together. Shared with everyone.
## Project Gallery

### Our Working Prototype

![Working ESP32 Construction Clock](clock-working.jpg)

Our first working animated construction clock.

### ESP32 Hardware

![ESP32 Cheap Yellow Display](esp32-hardware.jpg)

The ESP32-2432S028 circuit board used in our project.

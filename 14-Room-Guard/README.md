# Room Guard

An Arduino alarm that keeps watch over a room. When its sensor is 
disturbed, a buzzer and a red LED raise the alert.

![Circuit Photo](./Room-Guard.jpg)

## Components
- Arduino UNO R4 Minima
- 1x SW-520 tilt sensor
- 1x LDR (Light Dependent Resistor)
- 1x push button
- 1x LED
- 1x buzzer
- Resistors
- Breadboard + jumper wires

## How it works
The SW-520 is a simple switch that opens or closes when it is tilted or 
shaken. The Arduino reads it with `digitalRead()`, and when it detects 
movement it sounds the buzzer and lights the LED. The LDR gives an 
analog light reading, and the push button controls the alarm.

## What I learned
This project brings together skills from my earlier builds: the SW-520 
from my knock lock, the LDR from my night light, and the buzzer and LED 
alerts from my fire alarm, all working as one system.

## Note
This is a learning prototype, not a real security system.

## Ideas for next time
- An LCD to show the alarm status
- A Wi-Fi module to send phone notifications

# 🎆 New Year Game: 2026 → 2027

A handheld-style Arduino game made to welcome 2027. It uses a joystick for control, a 16x2 LCD for the screen, and a buzzer and LED for sound and light.

![Project setup](New_Year_Game.jpeg)

## ✨ Features

- New Year start screen: `2026 -> 2027`, `Click to Start`
- Custom LCD characters (a heart and a little stick figure)
- Joystick control, with a click to start
- Buzzer and blue LED for feedback

## 🧰 Components

| Component | Quantity |
|---|---|
| Arduino UNO R4 | 1 |
| 16x2 LCD (parallel interface) | 1 |
| Analog joystick module | 1 |
| Potentiometer (LCD contrast) | 1 |
| Buzzer | 1 |
| RGB LED | 1 |
| Resistors | As needed |
| Breadboard | 1 |
| Jumper wires | Several |
| USB-C cable | 1 |

## 🔌 Connections

Match the pin numbers to the ones defined in your sketch.

| Part | Connects to |
|---|---|
| Joystick VCC / GND | 5V / GND |
| Joystick VRx, VRy | Analog input pins |
| Joystick SW | Digital input pin |
| LCD RS, E, D4–D7 | Digital output pins |
| LCD contrast (V0) | Potentiometer middle pin |
| Buzzer | Digital pin and GND |
| RGB LEB | Digital pin, through a resistor and Common Cathode/Anode to GND/VCC|

## 🚀 Getting Started

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. In **Boards Manager**, install **Arduino UNO R4 Boards**.
3. Make sure the **LiquidCrystal** library is installed.
4. Build the circuit and connect the board with the USB-C cable.
5. Open the project sketch (`.ino`), then select your board and port.
6. Click **Upload**.

## 🎮 How to Play

1. Power on the board and wait for the start screen.
2. Click the joystick to start.
3. Use the joystick to play.

## 🛠️ Troubleshooting

| Problem | Try this |
|---|---|
| LCD is lit but shows no text | Turn the contrast potentiometer |
| Joystick does not respond | Check its 5V, GND and signal wires |
| No sound | Check the buzzer pin number in the sketch |
| Upload fails | Check the selected board and port |

## 🎉 Happy New Year 2027!

# 5x5x5 LED Cube (ATmega8L)

A standalone 5x5x5 green diffused LED cube powered by an **ATmega8L** microcontroller and **74HC595** shift registers. The entire control circuit is hand-assembled on a 5V perfboard and runs on the microcontroller's internal 8 MHz oscillator with no external crystal required.

<p align="center">
  <img src="assets/cube_working.jpeg" alt="5x5x5 Green LED Cube Powered On" width="400"/>
</p>

---

## Features

- **Standalone 5V Operation:** Runs directly off a regulated 5V supply on a custom perfboard layout.
- **Minimal-Component Clocking:** Uses the ATmega8L's internal 8 MHz RC oscillator.
- **Multiplexed 3D Matrix:** 25 columns driven by cascaded 74HC595 shift registers and 5 common layers switched via transistors.
- **Rigid Matrix Construction:** Built using separate copper wires for uniform LED spacing and structural rigidity rather than relying on LED lead length.
- **In-Circuit Programming:** Includes an onboard 6-pin ISP header for easy firmware updates using an Arduino as ISP.

---

## Photos & Demo

| Single 5×5 LED Layer Jig | Fully Assembled 5×5×5 Matrix |
| :---: | :---: |
| <img src="assets/led_layer.jpeg" alt="Soldering a 5x5 LED layer on cardboard jig" width="350"/> | <img src="assets/fully_assembled.jpeg" alt="Fully assembled 5x5x5 LED cube" width="350"/> |

| Internal Controller Circuit | Perfboard Backside Wiring |
| :---: | :---: |
| <img src="assets/Internal_circuit.jpeg" alt="Internal ATmega8L and 74HC595 perfboard circuit" width="350"/> | <img src="assets/Circuit_backside.jpeg" alt="Perfboard backside soldering and wiring" width="350"/> |

# Demo Video

<p align="center">
  <a href="https://youtube.com/shorts/nAw7oAfY8k0">
    <img src="assets/led_cube__final.jpeg" alt="Watch the 45-second 5x5x5 LED cube demo on YouTube" width="400"/>
  </a>
  <br/>
  <a href="https://youtube.com/shorts/nAw7oAfY8k0"><strong>▶ Watch the 45-second demo on YouTube</strong></a>
</p>

---

## Circuit Diagram

![Circuit Diagram](docs/circuit_diagram.png)


### Hardware Architecture
- **Column Control (25 lines):** Driven by 4 cascaded 74HC595 serial-in, parallel-out shift registers to minimize microcontroller I/O usage.
- **Layer Control (5 lines):** Each horizontal layer is switched through an NPN transistor with a 1 kOhm base resistor, allowing fast Persistence of Vision (POV) multiplexing.
- **Power Stability:** Includes a bulk electrolytic capacitor on the main 5V rail, 0.1 uF decoupling capacitors near the ATmega8L and shift registers, and a tied `AVCC` rail.

---

## Hardware & Bill of Materials

| Component | Qty | Notes |
| :--- | :---: | :--- |
| **ATmega8L** (DIP-28) | 1 | Mounted in a 28-pin DIP socket |
| **5mm Green Diffused LEDs** | 125 | Arranged in a 5x5x5 matrix |
| **74HC595** Shift Registers | 4 | Cascaded to drive the 25 anode/cathode columns |
| **NPN Transistors** | 5 | Layer switching (e.g., BC547 / 2N2222) |
| **1 kOhm Resistors** | 5 | Base resistors for layer switching transistors |
| **Current-Limiting Resistors** | 25 | For the 25 LED columns |
| **10 kOhm Resistor** | 1 | Pull-up resistor on the ATmega8L `RESET` pin |
| **0.1 uF Ceramic Capacitors** | - | Decoupling caps across IC power pins (`VCC`/`AVCC`) |
| **Bulk Electrolytic Capacitor** | 1 | Power rail stabilization on the 5V bus |
| **6-Pin ISP Header** | 1 | For flashing firmware via Arduino as ISP |
| **Copper Wire & Perfboard** | - | Separate copper wires for cube spacing; perfboard for controller |

---

## Firmware Setup & Flashing

The firmware is compiled in the **Arduino IDE** using **MiniCore** and flashed via **Arduino as ISP**.

### 1. Install MiniCore
1. Open the Arduino IDE and go to **File -> Preferences**.
2. Add the following URL to **Additional Boards Manager URLs**:
   ```text
   https://mcudude.github.io/MiniCore/package_MCUdude_MiniCore_index.json
   ```
3. Open **Tools -> Board -> Boards Manager**, search for **MiniCore**, and install it.

### 2. Board Configuration
Select the following settings under **Tools**:
- **Board:** `ATmega8`
- **Clock:** `Internal 8 MHz`
- **BOD:** `Disabled` (or `2.7V`)
- **Programmer:** `Arduino as ISP`

### 3. Burn Bootloader & Upload
1. Connect your Arduino (loaded with the `ArduinoISP` sketch) to the cube's **6-pin ISP header**.
2. Click **Tools -> Burn Bootloader** once to set the fuses for the internal 8 MHz clock.
3. Upload the sketch using **Sketch -> Upload Using Programmer**.

> **ATmega8 Register Note:** Unlike the ATmega328P, the ATmega8 uses the `TIMSK` register rather than `TIMSK1` for Timer1 interrupt masking. The firmware is configured accordingly for native ATmega8L compatibility.

---

## Repository Structure

```text
5x5x5-led-cube/
├── assets/
│   └── photos/
│       ├── demo.gif              # Short animation clip of the cube running
│       ├── cube_front.jpg        # Completed cube photo
│       ├── perfboard_top.jpg     # Controller board close-up
│       ├── matrix_build.jpg      # Copper wire matrix assembly
│       └── cube_lit.jpg          # Cube lit up in the dark
├── docs/
│   ├── schematic.png             # Circuit diagram image (for README display)
│   └── schematic.pdf             # Optional high-res/printable schematic
├── firmware/
│   └── led_cube_5x5x5/
│       └── led_cube_5x5x5.ino    # Main Arduino/C++ sketch
├── LICENSE                       # MIT License file
└── README.md                     # Project documentation
```

---

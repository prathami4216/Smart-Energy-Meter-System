# Smart Energy Meter System (Wokwi Simulation)

> **Simulation-only educational model.** Two Wokwi potentiometers stand in for voltage- and current-sensor outputs. This project is not a calibrated energy meter and must never be connected to mains electricity. The displayed values are simulated estimates, not utility-billing measurements.

## Overview

An Arduino Uno reads two analog inputs and models a single-phase energy meter. It calculates voltage, current, estimated real power, accumulated energy, and estimated cost. An SSD1306 OLED displays the results, a simulated microSD card stores CSV records, and a push button requests a manual record through an external interrupt.

## Features

- Simulated voltage input (A0), mapped to 180–260 V.
- Simulated current input (A1), mapped to 0–10 A.
- Estimated real power using `P = V × I × PF`, with a fixed demonstration power factor of 0.90.
- Energy integration in kWh using elapsed time from `millis()`.
- Estimated cost using a configurable example tariff (default Rs 8/kWh).
- OLED display, microSD CSV logging, button interrupt, and serial commands.

## Components in Wokwi

| Component | Qty | Purpose |
|---|---:|---|
| Arduino Uno | 1 | Main controller |
| Potentiometer | 2 | Simulated voltage and current sensor signals |
| SSD1306 128×64 OLED | 1 | Display |
| MicroSD card | 1 | CSV data storage |
| Pushbutton | 1 | Manual logging request |

## Pin connections

| Part pin | Arduino Uno |
|---|---|
| Voltage potentiometer SIG | A0 |
| Current potentiometer SIG | A1 |
| Both potentiometers VCC/GND | 5V/GND |
| OLED SDA | A4 |
| OLED SCL | A5 |
| OLED VCC/GND | 5V/GND |
| SD CS | D10 |
| SD SCK | D13 |
| SD DI (MOSI) | D11 |
| SD DO (MISO) | D12 |
| SD VCC/GND | 5V/GND |
| Pushbutton contact 1 | D2 |
| Pushbutton contact 2 | GND |

## How to run in Wokwi

1. Create a new Arduino Uno project at <https://wokwi.com/>.
2. Replace `diagram.json` with this repository's circuit file.
3. Replace `sketch.ino` with this repository's source file.
4. Add `libraries.txt` with the two Adafruit library names shown in the file.
5. Start the simulation and open the Serial Monitor at 9600 baud with Newline selected.
6. Turn the voltage and current potentiometers while the simulation runs. The values are mapped from the ADC readings.
7. Observe the OLED and use the commands below to inspect readings and stored data.

## Serial commands

| Command | Action |
|---|---|
| `HELP` | List commands |
| `STATUS` | Print current values and logger status |
| `LOG` | Save a manual record |
| `SHOW` | Print `energy.csv` contents |
| `INTERVAL 3` | Set automatic logging interval to 3 seconds (allowed: 2–60) |
| `TARIFF 8.5` | Set example tariff in Rs/kWh (allowed: 0–1000) |
| `RESET` | Reset session energy and cost; existing CSV rows are preserved |

## Calculations

- Voltage: maps A0 from ADC 0–1023 to 180–260 V.
- Current: maps A1 from ADC 0–1023 to 0–10 A.
- Estimated real power: `P(W) = V × I × 0.90`.
- Energy: `E(kWh) += P(W) × elapsed_ms / 3,600,000,000`.
- Estimated cost: `Cost(Rs) = E(kWh) × tariff(Rs/kWh)`.

The fixed power factor is an illustrative assumption. Actual AC real-power measurement requires appropriate, calibrated measurement hardware and power-factor measurement. This simulation does not model waveform shape, phase angle, harmonics, or sensor calibration.

## CSV format

The SD card file is `energy.csv`:

```csv
uptime_s,voltage_V,current_A,power_W,energy_kWh,tariff_Rs_per_kWh,cost_Rs,trigger
```

Trigger values include `STARTUP`, `AUTO`, `BUTTON`, `SERIAL`, and `RESET`.

## Testing checklist

- [ ] Simulation starts and OLED initializes.
- [ ] SD card initializes and `energy.csv` is created.
- [ ] Turning the voltage potentiometer changes simulated voltage.
- [ ] Turning the current potentiometer changes simulated current.
- [ ] Estimated power changes when voltage/current changes.
- [ ] Energy increases over elapsed simulation time when power is non-zero.
- [ ] Automatic logging appends rows at the selected interval.
- [ ] Button press appends a `BUTTON` row.
- [ ] `LOG`, `STATUS`, and `SHOW` work.
- [ ] `INTERVAL 3` changes the automatic logging interval.
- [ ] `TARIFF 8.5` updates estimated cost.
- [ ] `RESET` clears session energy while preserving prior CSV rows.

Record actual Pass/Fail results and add your own screenshots under `screenshots/` before submission.

## Repository structure

```text
smart-energy-meter/
├── sketch.ino
├── diagram.json
├── libraries.txt
├── README.md
└── screenshots/
    ├── circuit.png
    ├── oled-display.png
    ├── serial-monitor.png
    └── csv-records.png
```

## Limitations and future work

- Inputs are potentiometer simulations, not actual voltage/current sensors.
- The fixed power factor and linear mappings are for demonstrating calculations only.
- No real-time clock is included; timestamps are elapsed seconds since reset.
- Future educational extensions could include a simulated RTC, graphing exported CSV data, or a low-voltage isolated sensor setup designed and supervised by a qualified instructor.

## Safety

Never connect an Arduino, breadboard, potentiometer, or this simulation circuit directly to a wall outlet or mains wiring. This project is simulation-only. Do not treat its output as certified energy or billing data.

## References

- Wokwi Arduino Uno: <https://docs.wokwi.com/parts/wokwi-arduino-uno>
- Wokwi potentiometer: <https://docs.wokwi.com/parts/wokwi-potentiometer>
- Wokwi SSD1306 OLED: <https://docs.wokwi.com/parts/board-ssd1306>
- Wokwi microSD card: <https://docs.wokwi.com/parts/wokwi-microsd-card>
- Wokwi pushbutton: <https://docs.wokwi.com/parts/wokwi-pushbutton>
- Arduino documentation: <https://docs.arduino.cc/>

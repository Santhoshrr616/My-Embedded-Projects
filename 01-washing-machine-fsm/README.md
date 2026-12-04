# 01 - Washing Machine Controller Firmware (FSM & Hardware Interrupts)

An embedded firmware prototype simulating a real-world washing machine controller using **Finite State Machine (FSM)** architecture, **non-blocking timers (`millis()`)**, and a **hardware interrupt-based door safety interlock**.

## Live Simulation
Run and test the circuit directly in your browser:
- **Wokwi Simulation Link:** [Click here to run on Wokwi](https://wokwi.com/projects/482475678064885761)

## State Flow (FSM Architecture)
`IDLE` -> `FILL` -> `WASH (10s)` -> `RINSE (6s)` -> `SPIN (5s)` -> `DONE` -> `IDLE`

- Opening the door at any active stage immediately triggers **`STATE_DOOR_PAUSE`**, cutting off all motor and valve outputs until the door is closed and Start is pressed again.

## Key Firmware Features (v1.0)
- **Finite State Machine (FSM):** Clean `enum` and `switch-case` state transitions for predictable appliance control.
- **Instant Safety Interlock:** Hardware external interrupt (`INT0` on Pin `D2`) immediately shuts off valve and motor pins if the door opens mid-cycle.
- **Non-Blocking Timing:** Uses `millis()` instead of blocking `delay()` loops so the system stays responsive to inputs and safety events.
- **Volatile State Handling:** Uses `volatile` flags for safe data sharing between the Interrupt Service Routine (ISR) and the main control loop.
- **Real-Time Feedback:** 16x2 I2C LCD displays active stage and remaining countdown; piezo buzzer alerts on door-open faults and cycle completion.

## Pin Configuration

| Component | Arduino Pin | Function |
|---|---|---|
| Slide Switch | `D2` (`INT0`) | Door Lock Sensor (Hardware Interrupt, `INPUT_PULLUP`) |
| Push Button 1 | `D3` | Start / Resume Cycle (`INPUT_PULLUP`) |
| Push Button 2 | `D4` | Water Level Full Sensor (`INPUT_PULLUP`) |
| Blue LED (+ 220 ohm) | `D8` | Water Inlet Valve Indicator |
| Green LED (+ 220 ohm) | `D9` | Wash / Rinse Motor Indicator |
| Red LED (+ 220 ohm) | `D10` | Spin Motor Indicator |
| Piezo Buzzer | `D11` | Door Safety Alert & Cycle Complete Beep |
| 16x2 LCD (I2C) | `A4` (SDA), `A5` (SCL) | State & Countdown Timer Display |

## Circuit & Working Screenshots
<img width="950" height="876" alt="WashingMachineSimulation" src="https://github.com/user-attachments/assets/8e2adb36-840b-4250-a328-0ed86c7faace" />



<img width="952" height="901" alt="WashineMachineSimulation1" src="https://github.com/user-attachments/assets/a17cd59f-b586-4715-9a70-039159426235" />



## Files in This Folder
- `sketch.ino` — Main Embedded C firmware code
- `diagram.json` — Wokwi circuit wiring and component configuration

## Planned Upgrades
- [ ] Replace the digital water-level switch with an Analog Potentiometer (ADC) for continuous water-level monitoring.
- [ ] Port the logic to bare-metal register-level Embedded C.
- [ ] Design a 2-layer controller PCB in KiCad with N-Channel MOSFET drivers and freewheeling diodes.

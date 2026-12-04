# TI C2000 (TMS320F28379D) ePWM Firmware: H-Bridge Inverter & Buck-Boost Converter

Bare-metal, register-level **C** firmware developed in **Code Composer Studio (CCS)** for the **TI LAUNCHXL-F28379D** (200 MHz dual-core C28x DSP). This repository implements hardware-timed ePWM gate-drive signals for two power-electronics topologies—zero CPU overhead once configured—and verifies all switching sequences, shoot-through dead-band intervals, and full H-bridge hardware output on Digital Storage Oscilloscopes (DSOs).

---

## 1. Single-Phase H-Bridge Inverter (180° Conduction Mode)

**Source File:** [`single_phase_inverter_180deg.c`](single_phase_inverter_180deg.c)

Generates four complementary 50 Hz square-wave gate-drive pulses across two ePWM modules (`EPWM1` and `EPWM2`) with hardware-enforced **Dead-Band (DB)** insertion to prevent DC-bus shoot-through between top and bottom switches.

### Switching & Pin Mapping

| Inverter Leg | ePWM Channel | DSP Pin / Header | Switch | Conduction Window |
| :--- | :---: | :---: | :---: | :---: |
| **Leg A (Top)** | `EPWM1A` | `GPIO0` (Pin 40) | $S_1$ | $0^\circ - 180^\circ$ ($+V_{dc}$ with $S_4$) |
| **Leg A (Bottom)** | `EPWM1B` | `GPIO1` (Pin 39) | $S_2$ | $180^\circ - 360^\circ$ ($-V_{dc}$ with $S_3$) |
| **Leg B (Top)** | `EPWM2A` | `GPIO2` (Pin 38) | $S_3$ | $180^\circ - 360^\circ$ (Exact inverse of $S_1$) |
| **Leg B (Bottom)** | `EPWM2B` | `GPIO3` (Pin 37) | $S_4$ | $0^\circ - 180^\circ$ (Exact inverse of $S_2$) |

### Key Register Configuration
* **Clock Prescaling:** `EPWMCLK = 100 MHz`, `HSPCLKDIV = /1`, `CLKDIV = /64` $\rightarrow$ $f_{\text{TBCLK}} = 1.5625\text{ MHz}$ (required so a 50 Hz period fits inside the 16-bit `TBPRD` register).
* **Time-Base & Compare:** Up-count mode (`TB_COUNT_UP`), `TBPRD = 31249`, `CMPA = 15625` (50% duty / $180^\circ$ crossover), shadow-loaded at `CTR = 0`.
* **Hardware Dead-Band:** Active-High Complementary (`DB_ACTV_HIC`), `DB_FULL_ENABLE`, `DBRED = DBFED = 5` counts ($\approx 3.2\,\mu\text{s}$ shoot-through protection per leg).

### Hardware Verification (Rigol DSO & Bench Setup)

**Physical Hardware Bench Setup (F28379D + Soldered H-Bridge + 10 Ω / 35 W Load + Rigol DP832):**
![Hardware Setup](<Inverter(ckt diagram).jpeg>)

**Measured Bipolar AC Square-Wave Output Across Load ($V_{\text{amp}} = 9.42\text{ V}$):**
![Inverter AC Output Waveform](<Inveter(output).jpeg>)

**Leg A Complementary Gate Pulses (`GPIO0` & `GPIO1` — 50 Hz):**
![Leg A Gate Pulses](leg_a_pulses.png)

**Leg B Complementary Gate Pulses (`GPIO2` & `GPIO3` — 50 Hz):**
![Leg B Gate Pulses](leg_b_pulses.png)

**Dead-Band Verification (Non-Overlapping Transition):**
![Dead-Band Verification](deadband_zoom.png)

---

## 2. Buck-Boost Converter Variable PWM Generator

**Source File:** [`buckboost_pwm.c`](buckboost_pwm.c)

Generates a symmetric, center-aligned PWM waveform on `GPIO0` (`EPWM1A`) using **Up-Down Count Mode** (`TB_COUNT_UPDOWN`) at the full `100 MHz` `TBCLK` (`CLKDIV = /1`, `HSPCLKDIV = /1`) for high-frequency DC-DC converter switching.

* **Period Formula:** $\text{TBPRD} = \frac{f_{\text{TBCLK}}}{2 \cdot f_{sw}}$
* **Duty Formula:** $\text{CMPA} = \text{TBPRD} \times (1 - D)$

### Hardware Verification (Rigol DHO924 DSO)

| Test Case | Target $f_{sw}$ | Measured $f_{sw}$ | Target Duty | Measured Duty |
| :--- | :---: | :---: | :---: | :---: |
| **Case 1** | $25.0\text{ kHz}$ | **$25.000\text{ kHz}$** | $40.0\%$ | **$40.0\%$** |
| **Case 2** | $50.0\text{ kHz}$ | **$50.000\text{ kHz}$** | $50.0\%$ | **$50.0\%$** |

**25 kHz @ 40% Duty Cycle:**
![25kHz 40% Duty PWM](pwm_25khz_40duty.png)

**50 kHz @ 50% Duty Cycle:**
![50kHz 50% Duty PWM](pwm_50khz_50duty.png)

---

## Build & Flash Instructions (Code Composer Studio)
1. Create a new **Driverlib + Bit-Field Empty Example CCS Project** targeting `LAUNCHXL-F28379D`.
2. For standalone Flash execution, include `2837xD_FLASH_lnk_cpu1.cmd` and exclude `2837xD_RAM_lnk_cpu1.cmd` from the build.
3. Replace the main source file with either `single_phase_inverter_180deg.c` or `buckboost_pwm.c`, build (`Ctrl+B`), and flash/debug (`F5`).

## Tools & Hardware
* **Microcontroller:** TI C2000 TMS320F28379D LaunchPad (`LAUNCHXL-F28379D`)
* **IDE & Toolchain:** TI Code Composer Studio (CCS), C2000Ware Bit-Field Headers
* **Measurement & Power:** Rigol MHO5054 & DHO924 Digital Storage Oscilloscopes, Rigol DP832 Programmable DC Power Supply

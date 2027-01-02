# Home Power Monitor

Hardware and software for measuring and metering power drawn through a residential breaker panel. The board monitors **22 individual current transformer (CT) channels** (for mains and individual branch circuits) alongside a low-voltage AC reference input, and exposes measurements over **10/100 Ethernet** (with **PoE** support) for logging by a companion Docker application.

> **Status:** Hardware design (`Rev A`) is complete in KiCad. Firmware, backend logging software, and mechanical enclosure design are coming next.

---

## Board Renders

![Home Power Monitor Rev A 3D Render](hdw/rev_a/home_power_monitor/Renders/blender.png)

![Home Power Monitor Rev A Animated Render](hdw/rev_a/home_power_monitor/Renders/261227_203300/home_power_monitor.gif)

---

## Overview & Key Features

| Category | Details |
| :--- | :--- |
| **Microcontroller** | Microchip **PIC32MZ2048EFM100-I/GJX** (`U1301`) with 8 MHz primary oscillator (`ASE-8.000MHz`) and 32.768 kHz RTC clock (`ECS-327KE`) |
| **External Flash** | 128 Mbit (16 MB) QSPI NOR Flash (`W25Q128JVP`, `U2101`) |
| **Current Sensing** | **22 × CT channels** via 3.5 mm jacks (`J2301`–`J4401`, CUI `SJ-3523-SMT`), each conditioned with an `MCP6N11-001` instrumentation amplifier, clamping diodes (`NSR0240P2T5G`), and RC anti-aliasing filters |
| **Voltage Sensing** | **9 VAC nominal** AC-AC adapter input (`J2201`, 2.5 mm barrel jack) feeding a 100 kΩ / 7.5 kΩ divider and `MCP6N11-001` instrumentation amplifier (`U2201`) — keeps mains voltage off the PCB, and uses a 2.5 mm jack so it cannot be plugged into the 2.1 mm `+12V` DC jack |
| **Analog Reference** | Precision `+1.6V_REF` rail from TI `REF35160QDBVR` (`U2001`), buffered with `MCP6N11-001` (`U2002`) |
| **Ethernet & PoE** | 10/100 Ethernet PHY (`LAN8720A`, `U1501`) over RMII with dedicated 50 MHz oscillator (`X1501`) and PoE magnetics RJ45 jack (`ARJP11A-MASA-B-A-EMU2`, `J1001`); isolated PoE flyback power stage using TI `TPS23755` (`U801`) and Würth `7491199112` (`T801`) |
| **Power Supplies** | `+12V` DC barrel jack (`J201`, 2.1 mm) with `TPS3700DSET` window supervisor and `TPS259474LRPWR` eFuse; `+3.3V` system buck (`TPS62150A`, `U402`); `+1.2V_ETH` low-noise LDO (`TPS7A92`, `U602`) |
| **Rail Telemetry** | 4 × TI `INA231A` power/voltage/current monitors and 5 × Microchip `MCP9804` temperature sensors across power rails and board platform, plus DNP footprint for a `DS1683` elapsed-time counter (`U1601`) |
| **USB Debug Console** | USB-C receptacle (`J1401`, USB 2.0) with `TPD3S014` protection, Silicon Labs `CP2104` USB-to-UART bridge (`U1401`), and `TXB0102` level shifter |
| **Status & Controls** | 3 × green power-good LEDs (`+12V`, `+3.3V`, `+1.2V_ETH`), 4 × status LEDs (Heartbeat, Error, Reset, CPU Trap), and tactile reset pushbutton (`SW1101`, `MRST`) |
| **PCB Specs** | **150 × 100 mm**, 8-layer FR4 (`JLC08161H-1080`, ~1.6 mm, 1 oz outer / 0.5 oz inner, ENIG finish), 4 mounting holes (`H1901`–`H1904`) |

---

## How the Circuit Works

1. **Mains Isolation & Sensing**
   - External split-core current transformers plug into the 22 × 3.5 mm jacks (`J2301`–`J4401`) arranged along the top and bottom edges of the board. Each input is clamped, filtered, and amplified by a dedicated `MCP6N11-001` instrumentation amplifier biased around the buffered `+1.6V_REF` midpoint so bipolar AC waveforms map cleanly into the PIC32MZ ADC range.
   - Line voltage is sampled safely via an external 9 VAC wall adapter (`J2201`, 2.5 mm plug), divided down (100 kΩ / 7.5 kΩ), and similarly conditioned by an `MCP6N11-001` amplifier referenced to `+1.6V_REF`.

2. **Power Architecture & Monitoring**
   - The board can be powered from either **PoE** (`TPS23755` flyback converter, `U801`) or a **`+12V` DC adapter** (`J201`, 2.1 mm plug) protected by a `TPS3700DSET` supervisor and `TPS259474LRPWR` eFuse.
   - A `TPS62150A` synchronous buck produces the main `+3.3V` rail, and a `TPS7A92` low-noise LDO supplies the `+1.2V_ETH` core rail for the `LAN8720A` PHY (whose internal 1.2 V regulator is disabled via pin strapping).
   - Dedicated `INA231A` monitors (`0.02 Ω` shunts) and `MCP9804` temperature sensors report rail health over I²C.

| Subsystem | `INA231A` Address (7-bit) | `MCP9804` Address (7-bit) |
| :--- | :---: | :---: |
| `+12V` rail | `0x40` | `0x18` |
| `+3.3V` rail | `0x41` | `0x19` |
| `+1.2V_ETH` rail | `0x42` | `0x1A` |
| PoE | `0x43` | `0x1B` |
| Platform | — | `0x1C` |
| Elapsed-time counter (`DS1683`, DNP) | — | `0x6B` |

3. **Processing, Storage & Connectivity**
   - The `PIC32MZ2048EFM100` (`U1301`) samples the voltage and current channels, stores calibration/configuration or buffered logs in the 128 Mbit `W25Q128JVP` QSPI flash (`U2101`), and publishes telemetry over **10/100 Ethernet** (`LAN8720A` via RMII).
   - A **USB-C serial console** (`CP2104`) provides local debug output and diagnostics.

---

## Programming & Debugging

The PIC32MZ microcontroller is programmed and debugged over **ICSP** using an 8-pin, 2.54 mm single-row header (`J1101`, labeled **`PICKIT4`** on the silkscreen):

- **Recommended programmer:** Microchip **PICkit 4** (or pin-compatible Microchip ICSP debugger/programmer such as PICkit 5 / ICD 4 with appropriate adapter).
- **Header signals:** `~{PIC32MZ_MCLR}`, `+3.3V`, `GND`, `PIC32MZ_ICSPDAT`, and `PIC32MZ_ICSPCLK` (ESD-protected via `PESD5V0L5UYF`, `D1101`).
- **Debug serial console:** Connect a USB-C cable to `J1401` (`CP2104` virtual COM port).

---

## Hardware Design Tool & CI

- **KiCad version:** **KiCad 10.0** (verified in `.kicad_sch` / `.kicad_pcb` headers and `hdw/ci-config.json`).
- **Design rules:** `hdw/rev_a/home_power_monitor/home_power_monitor.kicad_dru` defines JLCPCB 8-layer (`JLC08161H-1080`) manufacturing constraints plus controlled-impedance rules for `Diff_90R` (USB), `Diff_100R` (Ethernet), and `SE_50R` (RMII / clocks / QSPI).
- **Automated CI:** [`.github/workflows/hardware.yml`](.github/workflows/hardware.yml) runs `tools/ci/kicad_ci.py` in the `kicad/kicad:10.0` container on changes to `hdw/**` or `tools/ci/**`. It performs:
  - Repository hygiene checks (including checking whether the committed schematic PDF is up to date)
  - ERC, DRC, and project library checks
  - Automated visual diff generation (`visual-diff.html` artifact)

To generate fabrication outputs manually:

```bash
python3 tools/ci/kicad_ci.py outputs hdw/rev_a/home_power_monitor --out <output-dir>
```

---

## Repository Organization

Currently the repository contains only the hardware design and its CI tooling. Software (firmware + Docker logging app) and mechanical (enclosure) directories will be added as those phases begin.

```text
home-power-monitor/
├── .github/workflows/
│   └── hardware.yml              # GitHub Actions KiCad CI workflow
├── hdw/
│   ├── ci-config.json            # Per-project CI rules and BOM field configuration
│   ├── design/                   # Design notes, reviews, and BOM consolidation HTML sheets
│   ├── project_lib/              # Custom KiCad symbols, footprints (.pretty), 3D STEP, and SPICE models
│   └── rev_a/
│       └── home_power_monitor/   # Rev A KiCad 10.0 project (schematics, PCB, DRU, BOM CSV/XLSX, PDF)
│           └── Renders/          # 3D board renders (blender.png and animated GIF)
├── tools/ci/
│   └── kicad_ci.py               # KiCad hygiene, ERC/DRC, visual diff, and fab output script
└── README.md
```

### Planned Additions

- `fw/` / `sw/` — PIC32MZ embedded firmware and companion Docker application for logging and visualizing power measurements.
- `mech/` — Enclosure CAD and mounting hardware for installation near a residential breaker panel.

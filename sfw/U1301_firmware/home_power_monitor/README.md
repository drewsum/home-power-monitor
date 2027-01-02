# Home Power Monitor Firmware (`U1301`)

Bare-bones VS Code / MPLAB CMake project for the **PIC32MZ2048EFM100-I/GJX** (`U1301`).

## Toolchain

- **Compiler:** MPLAB XC32 **v4.45** (`C:\Program Files\Microchip\xc32\v4.45`)
- **Device Pack:** `PIC32MZ-EF_DFP` **1.4.168** (`C:\Program Files\Microchip\MPLABX\v6.20\packs`)
- **Build System:** CMake + Ninja (managed by the VS Code MPLAB extensions)
- **Debugger:** **PICkit 4** (ICSP on `RB6`/`PGEC2` and `RB7`/`PGED2` → `ICESEL = ICS_PGx2`)

## Building in VS Code

Open `sfw/U1301_firmware/home_power_monitor` in VS Code with the Microchip MPLAB extensions installed and run the build task:

- **Task:** `home_power_monitor: default - Build` (debug)
- **Task:** `home_power_monitor: default - Build (Production)`

Or from the command line using MPLAB's bundled CMake/Ninja:

```powershell
$cmake = "$env:USERPROFILE\.mplab\app-finder\apps\cmake\v4.3.3\cmake-4.3.3-windows-x86_64\bin\cmake.exe"
& $cmake --preset home_power_monitor_default_conf -S cmake/home_power_monitor/default
& $cmake --build _build/home_power_monitor/default
```

Outputs are written to `out/home_power_monitor/` (`default.elf`, `default.hex`, `default.lss`).

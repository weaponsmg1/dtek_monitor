<p align="left">
  <img src="assets/icon.png" alt="DTEK Monitor" width="64" height="64" />
</p>

# DTEK Monitor

**English** | [Українська](README.uk.md)

A lightweight native C++ Windows desktop app (Dear ImGui + DirectX 11 + WebView2) that fetches power outage schedules directly from DTEK websites and shows them in a clean window without needing a browser. Takes ~1 MB on disk and ~15–20 MB RAM when idle. Works on **Windows 7 / 8 / 10 / 11**.

> Looking for the previous Electron / Node.js version? It is preserved in the [`node.js`](https://github.com/weaponsmg1/dtek_monitor/tree/node.js) branch.

![DTEK Monitor](assets/screenshots/main-dark.png)

![DTEK Monitor Light & Multi-Group](assets/screenshots/main-light.png)

![DTEK Monitor Settings](assets/screenshots/settings-dark.png)

## Download

Grab the portable `.exe` from [Releases](https://github.com/weaponsmg1/dtek_monitor/releases) — drop it into any folder and run, no installation needed.

## Features

- Native C++17 app with static runtime (~1 MB single `.exe`, low memory footprint).
- Works across all DTEK regions in Ukraine: Kyiv, Kyiv Oblast, Odesa, Dnipro, and Donetsk regions.
- First-run address picker with live DTEK autocomplete (city, street, building) saved to `dtek_monitor_settings.json` next to the `.exe`.
- If an address has two DTEK queues, you can view both or pick one — and configure notifications for either both or a single queue.
- Shows today's and tomorrow's schedules (once published by DTEK) and updates automatically at midnight.
- Separate optional Windows notifications for power-OFF and power-ON (on time or 5, 10, 15 min / custom minutes before), each with its own built-in or custom sound.
- Minimizes to system tray, optional Windows startup, dark & light themes, Ukrainian and English UI.

## Build from source

Open `C++/Dtek Monitor/Dtek Monitor.sln` in **Visual Studio 2022** (Desktop development with C++ workload). All dependencies (`Dear ImGui`, `nlohmann/json`, `WebView2`) are bundled in `vendor/`.

Build portable `.exe` (64-bit):

- Select `Release | x64` and build -> `C++/Dtek Monitor/x64/Release/DTEK Monitor.exe`

For 32-bit (x86):

- Select `Release | x86` and build -> `C++/Dtek Monitor/Release/DTEK Monitor.exe`

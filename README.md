<p align="left">
  <img src="assets/icon.png" alt="DTEK Monitor" width="64" height="64" />
</p>

# DTEK Monitor

**English** | [Українська](README.uk.md)

A lightweight Windows desktop app that fetches power outage schedules directly from DTEK websites and shows them in a clean window without needing a browser. Works on **Windows 7 / 8 / 10 / 11**.

> Looking for the previous Node.js version? It is preserved in the [`node.js`](https://github.com/weaponsmg1/dtek_monitor/tree/node.js) branch.

![DTEK Monitor](assets/screenshots/main-dark.png)

![DTEK Monitor Light & Multi-Group](assets/screenshots/main-light.png)

![DTEK Monitor Settings](assets/screenshots/settings-dark.png)

## Download

Grab the portable `.exe` from [Releases](https://github.com/weaponsmg1/dtek_monitor/releases) — drop it into any folder and run, no installation needed.

## Features

- Tiny portable file (~1 MB) that uses very little memory in the background.
- Works across all DTEK regions in Ukraine: Kyiv, Kyiv Oblast, Odesa, Dnipro, and Donetsk regions.
- **Multi-address monitoring**: add multiple streets/buildings (even across different DTEK regions) with custom labels (e.g., Home, Office) and live power status in the sidebar.
- **Per-address notifications & sounds**: configure separate Windows alerts for power-OFF, power-ON, and schedule changes independently for each address, with built-in or custom audio files.
- Modern dashboard with live countdown, daily power donut chart, and 24-hour visual bar schedule for today and tomorrow (auto-updates at midnight).
- If an address has multiple DTEK queues, view all of them or pick a specific one — and filter notifications per queue.
- Minimizes to system tray, optional Windows startup, adjustable UI scale (DPI), dark & light themes, Ukrainian and English UI.

## Build from source

Open `C++/Dtek Monitor/Dtek Monitor.sln` in Visual Studio 2022, select `Release | x64` (or `Release | x86` for 32-bit), and click Build.

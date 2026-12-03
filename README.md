<p align="center">
  <img width="700" alt="Holyland logo" src="port/ui/art/holyland.png" />
</p>

***

[![Release](https://img.shields.io/github/v/release/Voicedrew11/holyland?include_prereleases)](https://github.com/Voicedrew11/holyland/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/Voicedrew11/holyland/total)](https://github.com/Voicedrew11/holyland/releases)
[![Discord](https://img.shields.io/discord/1553561882843947149?label=Discord&logo=discord&logoColor=white&color=5865F2)](https://discord.gg/R4EKCs8RWH)

<a href="https://recomplauncher.com/game/holyland"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

Holyland is a native PC port of King's Field: The Ancient City (*King's Field IV*), built from the [kfiv-decomp](https://github.com/Voicedrew11/kfiv-decomp) decompilation of the PlayStation 2 game.

## Features

- Widescreen support (16:9, 16:10, 21:9, 32:9, or the shape of your screen)
- Internal resolution up to 8x
- Anti-aliasing (FXAA, SMAA, SMAA T2x)
- Anisotropic filtering
- 60+ fps, up to unlocked
- Adjustable field of view and draw distance
- Sharp font
- Quick save and quick load anywhere
- Automap and minimap
- Extended stats (durability, ailment timers, hit log, enemy health bars)
- Hands and hotkeys for weapons, spells and items
- Keyboard and mouse support
- Modern Twin-stick FPS controls
- Adjustable game speed
- Launcher with update notices
- Dozens of other little features

## Status

Game can be played from start to finish.

There are known issues with z-fighting. The reason we haven't addressed it is because all solutions we have came up with are extremely computationally expensive. We will figure something proper out in the future.

## Requirements

A dump of the North American PlayStation 2 release (`SLUS-20318`) in `.iso` or `.chd` format.

Windows (x64), Linux (x86-64, glibc 2.35 or newer) or macOS 13 or newer on Apple Silicon. A Vulkan GPU.

## macOS

Download `Holyland-<version>-macos-arm64.zip` from the [releases](https://github.com/Voicedrew11/holyland/releases/latest), unzip it and move `Holyland.app` into Applications.

- The app is not notarized by Apple, so the first time you open it macOS refuses. Open **System Settings > Privacy & Security**, scroll down and click **Open Anyway** next to Holyland. You only do this once.
- The first start builds the game on your Mac (a few minutes, once per version) and needs Apple's Command Line Tools. If they are missing, Holyland asks macOS to install them: accept, wait for the install to finish, then press Try again.
- Saves and settings are in `~/Library/Application Support/Holyland`.

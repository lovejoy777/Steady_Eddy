# Steady Eddy

A multi-world 2D side-scrolling platformer written in **eZ80 Assembly (ADL mode)** for the **Agon Light 2** single-board computer.

## Overview

Guide **Steady Eddy** across multiple worlds—from the Overworld to the Underground Cave—collecting coins, unlocking magic portals with potions, climbing ladders, riding moving platforms, and avoiding patrolling Gimps and Blobs.

## Features

* **Two Distinct Worlds:** World 1 (Overworld) and World 2 (The Cave) with unique tilesets, hazards, and layouts.
* **Interactive Characters & Lore:** Chat with Auntie Bunty, Denis the Miner, and read signposts along the way.
* **Difficulty Modes:** Toggle between **Easy** and **Hard** mode directly from the title menu.
* **Smooth Hardware-Accelerated Graphics:** Mode 8 (`320x240`, 64 colours, double-buffered) with custom `RGBA2222` tiles and hardware sprites.
* **Custom PCM Audio & BGM:** Multi-part background music and sound effects powered by the Agon VDP audio engine.
* **Dual Input Support:** Full keyboard and Atari-style GPIO joystick support.

## Controls

| Action | Keyboard | Joystick |
| :--- | :--- | :--- |
| **Move Left / Right** | Left / Right Arrows | Left / Right |
| **Climb Ladders / Read Signs** | Up / Down Arrows | Up / Down |
| **Jump / Select** | `Space` / `Enter` | Fire Button 1 |
| **Action** | `X` | Fire Button 2 |
| **Quit to MOS** | `Esc` | — |

### Title Menu Shortcuts
* **`P`** — Play Game
* **`S`** — The Story
* **`I`** — Instructions (3-page illustrated guide)
* **`C`** — Credits
* **`M`** — Toggle Easy / Hard Mode

## Building & Running

### Requirements
* [ez80asm](https://github.com/envenomator/agon-ez80asm) assembler
* [fab-agon-emulator](https://github.com/tomm/fab-agon-emulator) or real **Agon Light 2** hardware running MOS + VDP

### Assemble
```bash
ez80asm loader.asm steady_eddy.bin
```

# Run on Agon Light 2
```bash
LOAD steady_eddy.bin
RUN
```

## Credits
Code & Design: Steve (Lovejoy777)
Tiles & Sprites: Adapted from the Brackeys Platformer Bundle on itchio.
Special Thanks: The Discord development community, You know who you are.  ;-D
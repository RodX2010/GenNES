# GenNES

GenNES is a Nintendo Entertainment System (NES) emulator for Windows written in C++ and SDL.

![GenNES running nestest](https://github.com/RodX2010/GenNES/blob/master/Screenshot.png)

## Features
 
- 6502 CPU (official opcodes)
- Background and sprite rendering, with scrolling
- Audio: two pulse channels, triangle and noise
- Keyboard and controller input (player 1 and player 2)
- iNES ROMs, with basic NES 2.0 header support
- Mapper 0 (NROM)

## Usage

For Using GenNES, simply launch the executable (GenNES.exe). Once launched, it will open a 
Windows Explorer window for selecting a ROM, simply select a ROM, but notice not all games
might run.

## Controllers

GenNES, supports keyboard and controllers with the following key map:

| NES    | Keyboard (P1) |
|--------|---------------|
| D-pad  |   Arrow keys  |	
| A      |   X           |	 
| B      |   Z           |	 
| Start  |   Enter       |	
| Select |   Right Shift |

| NES    | Keyboard (P2) |
|--------|---------------|
| D-pad  |   WASD        |
| A      |   K           |
| B      |   J           |
| Start  |   I           |
| Select |   U		         |

| NES    | Controller           |
|--------|----------------------|
| D-pad  |   D-Pad/Analog		     |
| A      |   A (Xbox)           |
| B      |   X (Xbox)			        |
| Start  |   Start (Xbox)       |
| Select |   Back (Xbox)	       |


## How to compile

For compiling, follow these steps:
1. Install Visual Studio 2026 
2. Install the "Desktop development with C++" package via Visual Studio Installer
3. Simply clone the repo and compile.

## Current limitations 
 
- Only mapper 0 games are supported.
- No DMC audio channel or APU interrupts.
- PPU timing is scanline-based, so some raster effects may glitch.
- No Save RAM and no PAL support.

## AI Disclaimer

- AI was used for CPU instructions and help with debugging.

## Legal information

No games are included. Use ROMs you are legally entitled to use. This project is not affiliated with or endorsed by Nintendo.

$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot

$Repo = "https://github.com/akshu2012/PIXELPOCKET.git"

if (!(Get-Command git -ErrorAction SilentlyContinue)) {
    throw "Git is not installed."
}

if (Test-Path ".git") {
    throw "A Git repository already exists. Stop for inspection."
}

New-Item -ItemType Directory -Force -Path "docs","images" | Out-Null

@'
# PIXELPOCKET 🎮

An ESP32-powered retro gaming gadget with a 7-pin SPI OLED display and one-button control.

## Games
- Snake
- Pong
- Space Shooter
- Pixel Jump

## Hardware
- ESP32 DevKit
- SPI OLED display
- One push button

## Wiring

| Component | ESP32 |
|---|---|
| OLED GND | GND |
| OLED VCC | 3V3 |
| OLED D0 | GPIO 18 |
| OLED D1 | GPIO 23 |
| OLED RES | GPIO 17 |
| OLED DC | GPIO 16 |
| OLED CS | GPIO 5 |
| Button | GPIO 27 and GND |

## Controls
- Single click: scroll through games
- Double click: select a game
- Hold for 800 ms: return to menu
- Single click during gameplay: game-specific action

## Installation
1. Install Arduino IDE.
2. Install ESP32 board support.
3. Install the U8g2 library.
4. Open `PIXELPOCKET_RELEASE.ino`.
5. Select your ESP32 board and COM port.
6. Upload.

## Project Images
Add photographs of your assembled device to the `images` folder.

## License
Personal DIY and educational project.

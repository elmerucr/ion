![icon](./docs/ion_256x152_transparent.png)

## Introduction

ion is a retro-flavoured fantasy console written in C++ and scripted in Lua. Think chunky pixels on a 320×180 screen, a 256-colour Atari GTIA palette and the unmistakable voice of two emulated SID chips.

Making something is refreshingly simple: write a `main.lua`, put it in a folder or zip it into an `.ion` cartridge, and drop it onto the window.

## Under the hood

- 🎨 Sprite engine with flipping and doubling
- 🎵 Dual SID sound via reSID
- ⏱️ Four BPM-based timers
- 🌙 Lua scripting with a small, growing drawing API
- 📦 Folder or zip cartridges, powered by PhysicsFS
- 🔄 Warm reset (Alt+R) and cold reset (Alt+C)
- 🛠️ Built-in debug console (F10)

*THIS IS A WORK IN PROGRESS*

## Websites and Projects of Interest

* [Atari 8 Bit Family GTIA](https://lospec.com/palette-list/atari-8-bit-family-gtia) - Color palette of the Atari 8-Bit Family's GTIA Video Chip by PixelCrunch.
* [PhysicsFS](https://icculus.org/physfs/) - PhysicsFS is a library to provide abstract access to various archives by Icculus. It is intended for use in video games, and the design was somewhat inspired by Quake 3's file subsystem.
* [Lua](https://www.lua.org) - Lua is a powerful, efficient, lightweight, embeddable scripting language. It supports several programming styles: procedural, object-oriented, functional, data-driven, and data description.
* [PICO-8](https://www.lexaloffle.com/pico-8.php) - PICO-8 is a fantasy console for making, sharing and playing tiny games and other computer programs by lexaloffle.
* [Picotron](https://www.lexaloffle.com/picotron.php) - A Fantasy Workstation: a self-contained creative environment built for imaginary hardware.
* [reSID](http://www.zimmers.net/anonftp/pub/cbm/crossplatform/emulators/resid/index.html) - A Commodore 6581 and 8580 Sound Interface Device emulator by Dag Lem.
* [SDL Simple DirectMedia Layer](https://www.libsdl.org) - A cross-platform development library by Sam Lantinga designed to provide low level access to audio, keyboard, mouse, joystick, and graphics hardware.
* [stb](https://github.com/nothings/stb) - single-file public domain (or MIT licensed) libraries for C/C++
* [TIC-80](https://tic80.com) - TIC-80 is a free and open source fantasy computer for making, playing and sharing tiny games.

## References

## MIT License

Copyright (c) 2027 elmerucr

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

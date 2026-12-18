
Repo for peekboard a small desk display, showing some infos about this and that 

# peekboard

![Peekboard](images/render_front.png)
This is a practical and useful table display. Its meant to create a info dashboard to display all sorts of stuff. It could show your notifications and files or simply the time and date. 
This project is WOP so expect changes and updates in future!

# What is this

Peekboard is another project, made for the [Half life](https://halflife.hackclub.com) by Hackclub YSWS program. The motivation for this project was to build a display. Since bigger displays cost more money, this 4" TFT screen was everything that fit into the tight budget. Even though the limitations, I think it worked out quite nicely and im really excited to test it out myself.

The Board features as probably suspected a Microcontroller, display, some buttons and rotary encoders and a USB-C receptacle. The whole board fits into one hand!

# Project status

The project is as already said a WOP and there will come more polished versions of the project. Also in work is an enclosure for the display, that can be 3D printed.  

# Detailed description

More detailed description coming soon. For now refer to the images and the #What is this chapter.
-features
-controls
-menus
-settings

### Controls
```
┌──────────────────────┬──────────────────────────────────────────────┐
│ ENCODER              │                                              │
├──────────────────────┼──────────────────────────────────────────────┤
│ Turn                 │ Switch between info pages                    │
│ Press                │ Detail view of the current page              │
│ Long press           │ Open settings                                │
│ Turn while pressed   │ Adjust brightness directly                   │
├──────────────────────┼──────────────────────────────────────────────┤
│ BTN1 – HOME / BACK   │                                              │
├──────────────────────┼──────────────────────────────────────────────┤
│ Press                │ Back to the overview (dashboard)             │
│ Long press           │ Display off / standby, press again to wake   │
├──────────────────────┼──────────────────────────────────────────────┤
│ BTN2 – CAMERA        │                                              │
├──────────────────────┼──────────────────────────────────────────────┤
│ Press                │ Jump to camera view                          │
│                      │ (message if no camera is connected)          │
│                      │ In camera view → next camera                 │
│ Long press           │ Grid view of all cameras                     │
├──────────────────────┼──────────────────────────────────────────────┤
│ BTN3 – ACTION/MACRO  │                                              │
├──────────────────────┼──────────────────────────────────────────────┤
│ Press                │ Freely assignable in settings                │
│ Long press           │ Freely assignable in settings                │
├──────────────────────┼──────────────────────────────────────────────┤
│ STATUS LEDS          │                                              │
├──────────────────────┼──────────────────────────────────────────────┤
│ LED 1 – Power        │ On / off / standby                           │
│ LED 2 – Connection   │ Shows whether the PC is connected            │
└──────────────────────┴──────────────────────────────────────────────┘
```
### Menus
```
┌──────────────────────┬──────────────────────────────────────────────┐
│ MENUS                │                                              │
├──────────────────────┼──────────────────────────────────────────────┤
│ 1. Dashboard / Home  │ Most important data at a glance:             │
│                      │ CPU, GPU, temperatures, RAM,                 │
│                      │ network, clock, notifications                │
│ 2. PC health         │ CPU, GPU, RAM and temperatures in detail     │
│ 3. Network           │ Upload/download speed, total data, traffic   │
│ 4. Cameras           │ Single or grid view                          │
│                      │ Overlay: time and camera name                │
│ 5. Notifications     │ Discord, Slack, mail, calendar               │
│                      │ Each with app icon, title and short text     │
│ 6. Storage           │ Used/free space per drive                    │
│ 7. Media             │ Current song, progress bar etc.              │
│                      │ (details still open)                         │
├──────────────────────┼──────────────────────────────────────────────┤
│ OUTSIDE THE ROTATION │                                              │
├──────────────────────┼──────────────────────────────────────────────┤
│ Settings             │ Encoder long press                           │
│ Clock                │ Standby mode                                 │
└──────────────────────┴──────────────────────────────────────────────┘
```
### Settings
```
┌──────────────────────┬──────────────────────────────────────────────┐
│ SETTINGS             │                                              │
├──────────────────────┼──────────────────────────────────────────────┤
│ Display              │ Brightness, auto-dim time                    │
│ LEDs                 │ Brightness and custom colors                 │
│ Cameras              │ Camera selection and settings                │
│ BTN3                 │ Assign short and long press actions          │
│ Firmware             │ Version info / update                        │
└──────────────────────┴──────────────────────────────────────────────┘
```
# Use of Parts 

BRain: 
MCU - ESP32-S3-WROOM-1-N16R8

The ESP was used because of its DRAM that is much needed for the display. It has also the ability of wifi, which was part of the feature list as well.
Furthermore the usb c port is freely movable since its not on the ESP. 

CONTROLLS 

The Buttons are just basic buttons that I had laying around, same for the potentiometer.

PASSIVES

The passives perform various tasks. Some make some hardware configs for the ESP and others are for safety.

SAFETY

ESD and Fuse are for safety reasons as well.

PINS

The Display was just the easiest way to do incorporate the display as it comes with male headers pre-installed.

LDO

Because the ESP only runs on 3.3V, there is an LDO that lowers the current from the USB. Normally this wouldnt be a problem but since the USB is external there is no onboard LDO.

P-MOSFET

The P-Mosfet acts as a pwm dimmer.

SHIFTER

The LED shifter is to higher the current to 3.5 (5V) signal for the LEDs

# Motivation

There was no deeper motivation than to differentiate my skills more and test some new components. Half life gave the display topic and I went with it happily.

# Project journaling

Via the [Half life](https://halflife.hackclub.com) by Hackclub programm, several Journal entries have been made either in timelaps form or as written entry to track the project, that describe the project further. Right now they arent public, but either they will, or some screenshots will be added to the repo

# Assembly

![Lunarbie](images/render_front.png)
![Lunarbie](images/render_back.png)
The assembly should be quite beginnerfriendly. All components can be handsoldered onto a PCB that can be ordered by a manufacturer like [JLPCB](https://jlcpcb.com/). Maybe a video tutorial will be added later (if the repo is seen, but prob. not). 

# Schematic and components

![Lunarbie](images/schematic.png)
The board is powered by the ESP32-S3-WROOM-1-N16R8. It provides some power and data for flashing and firmware. The board also features another USB-C receptacle for main power of the TFT screen. This display is a 4" st7796 SPI TFT 480x320 screen, that is fairly big for its price. For navigation, setup and use, there are several buttons and rotary encoders.
If you want to see the schematic in more detail, have a look into the images folder!

# PCB

![Lunarbie](images/pcb.png)
The PCB is a simple 2 layer PCB with another silkscreen layer for cosmetic and organisational purposes. The board also has a standart GND pour and features routing on the front and backside.

closeup
![Lunarbie](images/pcb_detail.png)

# Firmware

There is no official firmware yet but there is some test software inside the repo and the basic firmware for the screen. More will follow soon.

**!Short disclaimer for half life!**

There is no finished .ino or .py file in the repo but there are some test script in other formats for the screen. The actual finished firmware will be created in the build week.

# BOM
This is the current BOM of the project. It contains every part but later will be made more coherent and user-friendly afterwards.

PEEKBOARD – bill of materials
				
| Item | Qty | Supplier | Cost/item | Total Cost | Link |
|---|:---:|---|---:|---:|---|
| 4" ST7796S SPI TFT 480×320 | 1 | EQV Official Store | $20.93 | $20.93 | [AliExpress](https://de.aliexpress.com/item/1005007609041421.html) |
| USBLC6-2SC6 | 1 | Shop Hui Li Long Store | $1.72 | $1.72 | [AliExpress](https://de.aliexpress.com/item/1005007348100430.html) |
| AP2112K-3.3TRG1 | 1 | IC chip Store | $2.36 | $2.36 | [AliExpress](https://de.aliexpress.com/item/1005005807114594.html) |
| AO3401A | 1 | Supermarket of electronic | $2.09 | $2.09 | [AliExpress](https://de.aliexpress.com/item/1005006220143887.html) |
| EC11 rotary encoder with switch | 1 | DQLZV Official Store | $1.27 | $1.27 | [AliExpress](https://de.aliexpress.com/item/1005007644083514.html) |
| 1206 PTC resettable fuse 0.75 A | 1 | IBUW Electronic Store | $1.93 | $1.93 | [AliExpress](https://de.aliexpress.com/item/1005005750933997.html) |
| 74AHCT1G125 (SOT-23-5) | 1 | DigiKey | $3.00 | $3.00 | [DigiKey](https://www.digikey.de/de/products/detail/texas-instruments/SN74AHCT1G125DBVR/376028) |
| ESP32-S3-WROOM-1-N16R8 | 1 | DigiKey | $1.00 | $1.00 | [DigiKey](https://www.digikey.de/de/products/detail/espressif-systems/ESP32-S3-WROOM-1-N16R8/16162642) |
| USB-C receptacle USB 2.0 16P | 1 | JLCPCB assembly | $1.00 | $1.00 | – |
| Capacitor 1 µF | 1 | JLCPCB assembly | $1.00 | $1.00 | – |
| Capacitor 10 µF | 7 | JLCPCB assembly | $1.00 | $9.00 | – |
| Capacitor 10 nF | 2 | JLCPCB assembly | $1.00 | $9.00 | – |
| Capacitor 100 nF | 4 | JLCPCB assembly | $1.00 | $4.00 | – |
| Resistor 10 kΩ | 4 | JLCPCB assembly | $1.00 | $4.00 | – |
| Resistor 5.1 kΩ | 2 | JLCPCB assembly | $1.00 | $2.00 | – |
| Resistor 100 Ω | 1 | JLCPCB assembly | $1.00 | $1.00 | – |
| Resistor 33 Ω | 1 | JLCPCB assembly | $1.00 | $1.00 | – |
| Resistor 330 Ω | 1 | JLCPCB assembly | $1.00 | $1.00 | – |
| SK6812 MINI-E | 2 | Own stock | $1.00 | $2.00 | – |
| THT tactile switch 6×6 mm | 5 | Own stock | $1.00 | $5.00 | – |
| PCB + assembly | 1 | JLCPCB | $15.00 | $15.00 | – |
| Estimated shipping | – | – | – | $3.30 | – |
| **Total** | | | | **$83.60** | |




# Smart Grind-by-Weight Documentation

Complete build instructions, parts list, and usage guide for the Smart Grind-by-Weight system.

---

## 📋 Table of Contents

- [Smart Grind-by-Weight Documentation](#smart-grind-by-weight-documentation)
  - [📋 Table of Contents](#-table-of-contents)
  - [🛠️ Parts List](#️-parts-list)
    - [3D Printed Parts](#3d-printed-parts)
    - [Fusion 360 Source Files](#fusion-360-source-files)
  - [📹 Assembly Video](#-assembly-video)
  - [🔌 Installation \& Wiring](#-installation--wiring)
    - [Pin Configuration](#pin-configuration)
    - [Recommended Wire Lengths](#recommended-wire-lengths)
    - [Installation Steps](#installation-steps)
  - [🚀 Firmware Installation](#-firmware-installation)
    - [🌐 Web Flasher (Recommended)](#-web-flasher-recommended)
    - [Command Line (Fallback)](#command-line-fallback)
  - [⚖️ Initial Calibration](#️-initial-calibration)
    - [Auto-Tune Motor Response](#auto-tune-motor-response)
    - [Diagnostics System](#diagnostics-system)
  - [📱 Usage Guide](#-usage-guide)
    - [Grinding Profiles](#grinding-profiles)
    - [Navigation](#navigation)
    - [Grind Settings](#grind-settings)
    - [Basic Operation](#basic-operation)
    - [Quick Scale View](#quick-scale-view)
    - [Display Modes](#display-modes)
    - [Idle Clock Face](#idle-clock-face)
  - [🗺️ User Interface Navigation](#️-user-interface-navigation)
  - [⚡ Automated Grind Flow](#-automated-grind-flow)
  - [🔵 Bluetooth Connectivity](#-bluetooth-connectivity)
  - [🔍 Diagnostic Report](#-diagnostic-report)
    - [Report Contents](#report-contents)
    - [Access Methods](#access-methods)
  - [📊 Analytics \& Data Export](#-analytics--data-export)
    - [Launch Interactive Dashboard](#launch-interactive-dashboard)
    - [Available Tools](#available-tools)
    - [Tools Directory Structure](#tools-directory-structure)
  - [🧠 Algorithm Details](#-algorithm-details)
    - [Grinding Algorithm](#grinding-algorithm)
  - [❓ Frequently Asked Questions](#-frequently-asked-questions)
  - [🔧 Troubleshooting](#-troubleshooting)

---
## 🛠️ Parts List

> **Note:** All links are **for reference only** — sellers and items are **not personally verified** unless explicitly stated.

- **[Waveshare ESP32-S3 1.64" AMOLED Touch Display](https://www.waveshare.com/esp32-s3-touch-amoled-1.64.htm)** — Main controller
- **[HX711 ADC module](https://nl.aliexpress.com/item/1005006851380544.html)** — Load cell amplifier
- **MAVIN or T70 load cell** (0.3 – 1 kg range) — Weight sensor
  ⚠️ Avoid cheap unshielded small load cells — accuracy will suffer
  - **Required dimensions:** 70 × 22 × 15 mm (L × H × D)
  - **Screw pattern:** 4 holes in rectangular layout (`: :` pattern), NOT linear (`. . . .`)
  - **1 kg:** Recommended. Suits portafilter use cases.
  - **0.3 kg:** Only suitable for dosing cups.
  - **Examples:**
    - [AliExpress T70](https://nl.aliexpress.com/item/1005009409460619.html)
    - [TinyTronics MAVIN](https://www.tinytronics.nl/en/sensors/weight-pressure-force/load-cells/mavin-load-cell-0.3kg)
    - [NA6 (Mavin) 0.3 / 1 kg](https://www.alibaba.com/product-detail/subject_1601564701384.html) - [NA6 that delivers to Germany](https://de.aliexpress.com/item/1005002600322988.html)
    - [T70 1 kg](https://nl.aliexpress.com/item/1005008658337192.html)
    - [P70 1 kg](https://nl.aliexpress.com/item/1005006257978435.html) (looks compatible with T70, not personally tested)
  - **Tested:** Only the 1 kg T70 and 0.3 kg Mavin load cells have been personally verified
- **6× M3 screws** (≈10 mm) — Mounting hardware
- **1000 µF capacitor** (≥10 V) — Brownout protection. Smaller values may work; larger voltage ratings (e.g. 25V) are fine but physically bigger, so check fitment. [Example (untested)](https://nl.aliexpress.com/item/1005006037906723.html)
- **Wires & Dupont connectors** — General wiring  
  Example: [22 AWG silicone wire set](https://www.aliexpress.com/item/2255800441309579.html)
- **Dupont connector kit** — [Example (untested)](https://nl.aliexpress.com/item/1005008995345289.html)
- **Angled pin headers** — [Example (untested)](https://nl.aliexpress.com/item/1005006149080284.html)
- **[JST-PH 4-pin male connector (optional)](https://nl.aliexpress.com/item/1005009479983500.html)** — Optional solder-free connection to Eureka

[<img src="../media/waveshare_board_wired_up_1.jpg" alt="Wired Waveshare Board" width="30%">](../media/waveshare_board_wired_up_1.jpg)

### 3D Printed Parts

All parts designed to print **without supports**. Keep the orientation of the STL files. Some holes are covered with thin plastic layers that you can easily remove.

**Print Settings:**
- **Material**: PETG (preferred) - Flexible enough for snap fits to work properly
- **Layer Height**: 0.2mm
- **Alternative**: PLA might work but will offer a reduced experience due to brittleness

**Default Eureka Parts** (`3d_files/`):

- **[Screen adapter](../3d_files/Waveshare%20AMOLED%201_64%20adapter.stl)** - Mounts Waveshare screen to Eureka location
- **[Back plate](../3d_files/Back%20plate.stl)** - Mounts to Eureka and holds HX711/load cell
- **[Cover plate](../3d_files/Cover.stl)** - Clean finishing cover
- **Cup holder** - Connects to load cell for dosing cup
  - **[54mm cup holder](../3d_files/54mm%20Cup%20holder.stl)** - For 54mm dosing cups
  - **[58mm cup holder](../3d_files/58mm%20Cup%20holder.stl)** - For 58mm dosing cups
- **Screw hole covers** - Hides screws and protects against coffee grounds
  - **[54mm hole cover](../3d_files/54mm%20Cup%20holder%20hole%20cover.stl)**
  - **[58mm hole cover](../3d_files/58mm%20Cup%20holder%20hole%20cover.stl)**

**Community Designs:**

Looking for grinder-specific mounts or portafilter holders? See **[Community 3D Designs](3D_PRINTS.md)** for portafilter holders, alternative screen mounts, and adaptations for other grinder models.

### Fusion 360 Source Files
- **[All components](https://a360.co/3HYgubb)** - Customizable source files

Use these to adjust mounts for your specific grinder. Cup holders available for 54mm and 58mm dosing cups.
Compatible dosing cup: [AliExpress 54mm Cup](https://nl.aliexpress.com/item/1005006526852408.html)

---

## 📹 Assembly Video

Watch the complete Eureka Mignon Specialita assembly process: **[YouTube Assembly Guide](https://youtu.be/-kfKjiwJsGM)**

---

## 🔌 Installation & Wiring

[<img src="../media/wiring_diagram.png" alt="Wiring Diagram" width="50%">](../media/wiring_diagram.png)

### Pin Configuration

**HX711 Load Cell Amplifier Connections:**
```
ESP32-S3 GPIO 2    →    HX711 SCK
ESP32-S3 GPIO 3    →    HX711 DOUT
ESP32-S3 3.3V      →    HX711 VCC
ESP32-S3 GND       →    HX711 GND
```

**Load Cell to HX711 Wiring:**
```
Load Cell           HX711
Red (E+)         →  E+
Black (E-)       →  E-
White (A-)       →  A-
Green (A+)       →  A+
Yellow (Shield)  →  GND
```

- Connect the load cell shield wire (usually yellow) to the HX711 GND
- The HX711 only has 1 GND pin - solder the shield wire to the backside of the pin header
- **Tip**: Keep the load cell wire as short as possible to reduce noise

### Recommended Wire Lengths

Advised lengths:
- **Load cell → HX711:** ~10 cm
- **Eureka → Waveshare board:** ~15 cm (image shows a slightly shorter lead; 15 cm gives comfortable slack)
- **Grinder harness → HX711:** ~30 cm to route from the housing feed-through to the amplifier without strain

These lengths fit the Eureka Mignon layout shown here; other grinders may require different cable lengths.

[<img src="../media/wiring%20length.jpg" alt="Wire Length Example" width="25%">](../media/wiring%20length.jpg)

**Eureka Mignon Connections:**

⚠️ **CRITICAL WARNING:** Always verify your specific Eureka's wiring independently! Wire colors vary between units and cannot be trusted. Use the numbered pin positions shown in the reference image.

Using the 4-pin Eureka plug pinout (see `../media/4-pin_Eureka_plug_pinout.png`), counting from left to right with the plug oriented with 'ribs' towards you:

[<img src="../media/4-pin_Eureka_plug_pinout.png" alt="4-Pin Eureka Plug Pinout" width="50%">](../media/4-pin_Eureka_plug_pinout.png)

```
ESP32-S3 5V        →    Pin 1 (5V power)
                        Pin 2 (Button signal - not used in this project)
ESP32-S3 GPIO 18   →    Pin 3 (Motor control signal)
ESP32-S3 GND       →    Pin 4 (Ground)
```

**4-Pin Eureka Plug Reference (Left to Right):**
- **Pin 1**: 5V power supply
- **Pin 2**: Button signal (unused in this project)  
- **Pin 3**: Motor control signal *(active-high — the motor runs when GPIO 18 drives this pin to ~3.3V)*
- **Pin 4**: Ground

⚠️ **VERIFY 5V:** Use a multimeter to confirm 5V pin - wire colors vary between units! The Waveshare board has reverse polarity protection, and button/motor wires can be swapped without risk of damage.

### Installation Steps

1. **Flash the firmware** on the Waveshare board (see Firmware Instructions below)
2. **Add the 1000μF capacitor** between 5V and ground (protects against brownouts)
3. **Create HX711 to Waveshare connection:**
   - Add angled pin headers to HX711 (VCC, GND, DOUT, SCK pins)
   - Connect dupont cables to Waveshare board
   - Load cell can be directly soldered to HX711 (Make the wires as short as possible. Connect shield wire as well to GND)
4. **For Eureka Mignon assembly:**
   - Disassemble top plate and front plate
   - Remove the button: unscrew from front plate, open grinder from below, unplug connector from powerboard, store plug+cable to revert mod later
   - Use JST-PH plug to connect to Waveshare board
   - **WARNING:** Wire colors vary significantly between Eureka units - always verify pin functions with a multimeter before connecting!
   - Mount Waveshare screen using 3D printed adapter where original screen was (the Waveshare screen with adapter replaces the original screen and reuses the original mounting screws)
   - Fish HX711 wire through housing, exit via button hole
   - Mount load cell and HX711 to 3D printed back plate
   - Clip 3D printed back plate onto Eureka Mignon
   - Connect plug to HX711
   - Add 3D printed cover plate and screw down
   - Add 3D printed dosing cup holder on load cell and screw down
   - Hide screws with 3D printed screw covers
5. **Calibrate load cell** (see [Initial Calibration](#️-initial-calibration)) 

---

## 🚀 Firmware Installation

### 🌐 Web Flasher (Recommended)
**[🔗 Open Web Flasher Tool](https://coffeegrinder.preetpatel.com)**

**Browser Compatibility:**
- ✅ **Chrome** (Desktop & Android) - Full support
- ✅ **Microsoft Edge** (Desktop) - Full support
- ❌ **Safari/iOS** - Not supported (use command line method below)
- ❌ **Firefox** - Not supported (use command line method below)

**Two-Step Installation Process:**

1. **First Install (Grinder → Install, USB - One Time Only)**
   - Connect ESP32 via USB cable
   - Use Chrome/Edge browser (desktop or Android)
   - Select firmware version from dropdown
   - Click "Flash via USB" - opens ESP Web Tools
   - After installation, device is ready for wireless updates

2. **Future Updates (My Grinder → Update, BLE - After Installation)**
   - Power on the grinder (Bluetooth is on by default and stays on)
   - Select firmware version from the Update dropdown
   - Click "Connect & Flash Firmware"
   - Update happens wirelessly - **no USB cable needed**

**Key Benefits:**
- ✅ **No downloads needed** - firmware hosted automatically
- ✅ **No command line** - simple web interface
- ✅ **Automatic version listing** - all releases available in dropdown
- ✅ **Wireless updates** - once installed, never need USB again

*Initial USB flashing powered by [ESP Web Tools](https://esphome.github.io/esp-web-tools/)*

### Command Line (Fallback)
```bash
# First time (USB) - if web flasher unavailable
python3 tools/grinder.py upload smart-grind-by-weight-vX.X.X.bin

# Updates (BLE) - device advertises whenever it is powered on
python3 tools/grinder.py upload smart-grind-by-weight-vX.X.X.bin
```

**Manual firmware download:** [Releases page](https://github.com/preetpatel/smart-grind-by-weight/releases)  
**Build from source:** See [DEVELOPMENT.md](DEVELOPMENT.md)

---

## ⚖️ Initial Calibration

After flashing firmware, calibrate the load cell for accurate measurements:

1. **Access calibration**: Menu → Calibrate (Tools section)
2. **Empty calibration**: Remove all weight from scale platform → Press OK
3. **Weight calibration**: 
   - Place known weight on scale (e.g., coffee mug with water)
   - Use +/- buttons to adjust displayed value to match actual weight
   - Press OK to complete

**Tip**: A coffee mug with water makes ideal calibration weight - weigh it on kitchen scale first.

### Auto-Tune Motor Response

The auto-tune feature models your grinder's motor response behavior by measuring the physical lag between relay activation and grounds production. This accounts for hardware variations like voltage differences (110V vs 220V), relay types (solid-state vs mechanical), and burr inertia across different grinder models. The default 50ms value works well for most setups, but if you experience unreliable pulse corrections or want to minimize coffee waste through hardware-specific optimization, run auto-tune via **Menu → Tune Pulses** (Tools section). The 1-2 minute calibration process finds the minimum reliable pulse duration for your specific hardware and saves it automatically.

### Diagnostics System

The system includes comprehensive load cell health monitoring accessible via **Menu → Diagnostics**. A warning icon (⚠) appears in the top-right corner when diagnostics are active - tap it to navigate directly to the diagnostics page.

**Diagnostic Types:**
1. **Load Cell Not Calibrated** - Appears until calibration is completed via Menu → Calibrate (Tools section)
2. **Sustained Noise** - Triggers after 60 seconds of excessive noise; clears after 120 seconds of acceptable levels
3. **Mechanical Instability** - Detects sudden weight drops during grinding (3+ events); auto-resets on next grind or via manual reset
4. **Load Cell Saturated** - Raw ADC reading pegged at a rail (0x000000/0xFFFFFF) for 10+ consecutive samples; indicates a load cell signal wiring fault (broken or miswired A+/A- wires). While active, weight-mode grinds are refused because there is no usable weight feedback; time mode still works. Clears automatically once healthy readings return

**Displayed Values:**
- **Motor Latency** - Current motor response latency in milliseconds (default: 50ms, or calibrated value from auto-tune)
- **Calibration Factor** - Load cell calibration factor from Menu → Calibrate (Tools section)

**Noise Floor Diagnostics:**

Access via **Menu → Diagnostics → Noise Floor**. These readings tell you how much a resting scale
wanders, which is what determines how many decimal places the weight display can honestly show and
how reliably pulse corrections can land.

Two separate series are reported. **Sample** describes a single raw ADC reading — the sensor's
intrinsic noise. **Display** describes the smoothed series the UI is actually built from, which is
what you would see move on screen.

| Value | Meaning |
|---|---|
| **Resolution** | Weight of one ADC count. The hard quantisation floor — no amount of filtering gets below it |
| **Sample rate** | Observed ADC rate. Should sit near 10 SPS; a very different number means the HX711 RATE pin is strapped wrong |
| **Sample sigma** | Standard deviation of single readings over 5 s |
| **Sample (ADC)** | The same figure in raw counts, useful when comparing setups before calibration |
| **Sample p-p** | Largest peak-to-peak excursion over the last 30 s. Catches intermittent spikes that a standard deviation averages away |
| **Display sigma** | Standard deviation of the smoothed series over 30 s |
| **Display p-p** | Peak-to-peak of the smoothed series over 30 s |
| **0.01g spread** | How many 0.01 g steps the display noise spans. **1 step** (green) means a hundredths digit would hold still; 2–3 (orange) means it would twitch; more (red) means that digit would show nothing but noise |
| **Noise level** | Whether noise is bad enough to cause slow taring (>2 s) or timeouts |

**Run 30s Noise Test** freezes a clean capture. Press it, then leave the scale completely
undisturbed for 30 seconds — the result is held on screen afterwards so you can pick the machine
back up and still read it. The same figures are also written to the BLE debug log, so
`python3 tools/grinder.py debug` will capture them for a bug report.

**Important:** Noise readings in grams require prior calibration, since they are derived from the
calibration factor. High readings indicate wiring issues — check the shield connection and use
shorter load cell leads. Run the test in a stable, vibration-free environment with a cup on the
scale and hands off.

---

## 📱 Usage Guide

### Grinding Profiles
All profiles are fully customizable. Default grind-by-weight targets (fallback time values shown in parenthesis):
- **Single**: 9 g (5 s)
- **Double**: 18 g (10 s)  
- **Custom**: 21.5 g (12 s)

> 💡 **Tip** – the target label always shows the active unit (`g` or `s`). Long-press to edit in whichever mode you are currently using. Targets clamp to 5–1000 g in weight mode and 0.1–25 s in time mode.
>
> ⚠️ A 0.1 s timed profile is not as repeatable as a 0.1 s top-up pulse. Timed grinds run the motor continuously and stop when the 20 ms control loop notices the target has elapsed (±20 ms, i.e. ±20 % at 100 ms) with no compensation for motor start-up lag, whereas the "+" pulse on the completion screen is timed exactly in hardware. For tiny doses, prefer the pulse.

### Navigation
- **Swipe left/right** to navigate between menu tabs
- **Swipe up/down** on the ready screen to toggle between grind-by-weight and grind-by-time modes (when enabled in Menu → Grind Settings)
- **Tap** to select profiles or buttons
- **Long press** on profile targets to edit/customize them

> **Color cues:** The GRIND button background turns **red** in weight mode and **blue** in time mode, so you always know which behaviour is armed.

### Grind Settings
Access **Menu → Grind Settings** to configure:
- **Swipe Gestures**: Enable/disable vertical swipe gestures for mode switching (default: disabled)
- **Time Mode**: Directly toggle between Weight and Time modes regardless of swipe setting
- **Start on Cup**: Start the active profile automatically when the scale gains ≈50 g within ~2 s (after a short post-boot warmup)
- **Return on Removal**: Leave the completion screen as soon as that cup weight drops back off the scale
- **Purging** *(Advanced)*: Control how the grinder saturates itself before weight-mode grinding
  - **Prime mode**: Keeps the coffee used to saturate the grinder, continues immediately
  - **Purge mode** (default): Prompts you to discard stale grinds before continuing
  - **Amount slider**: Configure purge/prime amount (0.1g-5.0g, default 1.0g). The stop point is coast-compensated (grounds keep arriving ~300ms after motor-off), so the configured amount is approximately what actually lands.
  - The purge prompt never changes this setting. To stop being asked, select Prime mode here

  *Explanation:* The time between motor start and grinds hitting the cup (grind latency) is used to predict the coast time (how long grinds will keep coming after the motor is disengaged). Purging clears stale coffee and saturates the grinder with fresh grounds, ensuring accurate latency detection. If you prefer to keep all coffee without manual intervention, select Prime mode.

### Basic Operation
These steps describe the default grind-by-weight workflow:
1. Select profile by tapping on the main screen
2. Long press the profile target to edit/customize the weight if needed
3. Place the dosing cup on the scale platform
4. Press the GRIND button – the scale will tare automatically
5. The system grinds to the precise target weight using the predictive algorithm
6. GRIND COMPLETE shows the final settled weight in grams (with statistics)

> Optional automation (Menu → Grind Settings): enable the new auto-start toggle to begin grinding as soon as the scale sees ~50 g arrive (no tare needed); the system waits for the load cell to gather enough quiet samples before arming itself, then auto-return jumps back to Ready whenever that cup is lifted off again.

Need the stock timed run? Enable swipe gestures in **Menu → Grind Settings**, then swipe up or down on the ready screen before you start; the GRIND button background turns blue to confirm time mode is active (red = weight). Alternatively, use the direct **Time Mode** toggle in the menu.

> **Top-up pulse button:** On the GRIND COMPLETE screen a "+" button appears next to OK in both weight and time mode. Each tap fires a fixed 100ms motor pulse (roughly 0.1–0.2 g) with no re-tare and no purge, so an 17.8 g shot can be nudged to 18.0 g. The weight on screen counts up live as the grounds land, and the button greys out until that pulse has settled — tap it again to add more.
>
> The finished weight stays on screen when you lift the cup. In weight mode the line above it says how the grind landed: *On target*, *0.2 g short* or *0.2 g over*.

### Quick Scale View
Need a simple live readout? Open **Menu → Scale** to jump into a full-screen weight display. Entering the page automatically tares the scale (using the same blocking overlay as the main workflow), and a large `TARE` button at the bottom lets you re-zero manually whenever you need.

### Display Modes
- **Arc Layout**: Clean, minimal arc-based interface
- **Nerdy Layout**: Detailed charts showing flow rates and real-time grinding analytics
- **Switching**: Tap anywhere on grind screen to switch between layouts during grinding

### Idle Clock Face
Left alone for five minutes, the grinder turns into a clock: the screen fills with the current time so it is readable from across the kitchen. Five minutes after that the backlight drops to the screensaver level and the clock stays put.

Touching the screen brings the normal UI straight back, and so does the slightest load on the scale — setting a cup down wakes it before you have finished putting it down, and **Start on Cup** still fires on that same placement if you have it enabled. The waking tap is swallowed by the clock face, so it can never trigger the button underneath it.

The face only appears once the clock has actually been set (by a Bluetooth client connecting, or over WiFi via SNTP) — an unsynced grinder just dims at five minutes as it always did. Turn it off entirely with **Menu → Display → Clock Face**.

---

## 🗺️ User Interface Navigation

```
Main Screen (swipe left/right between tabs, up/down to toggle weight/time mode if enabled)
|
+-- Single Profile 
|   |-- Weight display (long press to edit)
|   \-- GRIND button (red=weight, blue=time)
|
+-- Double Profile
|   |-- Weight display (long press to edit)
|   \-- GRIND button (red=weight, blue=time)
|
+-- Custom Profile
|   |-- Weight display (long press to edit)
|   \-- GRIND button (red=weight, blue=time)
|   \-- Grind completion (both modes): OK + PULSE buttons
|
\-- Menu (scrollable hub)
    |
    +-- Tools (quick actions)
    |   |-- Scale (live weight view with Tare action)
    |   |-- Calibrate (launch calibration workflow)
    |   |-- Tune Pulses (auto-tune motor latency)
    |   \-- Motor Test (1s safety pulse)
    |
    +-- Settings
    |   +-- Bluetooth
    |   |   |-- Bluetooth toggle (stays on until turned off)
    |   |   |-- Bluetooth startup toggle (auto-enable at boot, default on)
    |   |   \-- Connection status display
    |   |
    |   +-- Display
    |   |   |-- Normal brightness slider
    |   |   |-- Screensaver brightness slider
    |   |   |-- 24-Hour clock toggle (off = AM/PM, the default)
    |   |   \-- Clock Face toggle (idle screen becomes a clock, default on)
    |   |
    |   \-- Grind Settings
    |       |-- Swipe Gestures toggle (enable/disable vertical swipes)
    |       |-- Time Mode toggle (direct weight/time mode selection)
    |       |-- Start on Cup toggle (start when ≈50 g arrives within ~2 s)
    |       |-- Return on Removal toggle (drop back to Ready when that weight leaves)
    |       |-- Purging (Prime/Purge radio buttons)
    |       \-- Amount slider (0.1g-5.0g for purge/prime operation)
    |
    \-- Info
        +-- Diagnostics
        |   |-- Load Cell Status (calibration flag, calibration factor)
        |   |-- Noise Floor (std dev g/ADC, noise level indicator)
        |   |-- Active diagnostic warnings
        |   \-- Reset diagnostics button
        |
        +-- System Info
        |   |-- Firmware version & build number
        |   |-- Real-time weight sensor data (instant, samples, raw)
        |   |-- Uptime display
        |   \-- Memory usage
        |
        +-- Logs & Data
        |   |-- Logging toggle (enable/disable session file writing)
        |   |-- Sessions / Events / Measurements counters
        |   |-- Purge Logs button
        |   \-- Factory Reset button
        |
        \-- Lifetime Stats
            |-- Refresh Stats button
            |-- Total grinds, shots, weight
            |-- Motor runtime, uptime, accuracy
            \-- Pulse counts

During Grinding:
|-- Weight display & progress
|-- Tap anywhere: Arc ↔ Nerdy display modes
|-- STOP button
\-- Purge Confirmation (appears in Purge mode after grinder saturation)
    |-- "Empty the cup?" title
    |-- Weight of old grounds, and hours since the last grind
    |-- Stop button
    \-- Continue button (disabled while the cup is off the scale)

If a Grind Stops Early:
|-- What happened, in words
|-- Weight that had landed, and what to do next
\-- Close button
```

---

## ⚡ Automated Grind Flow

Want the scale to run itself? Enable the automation toggles in **Menu → Grind Settings**:

- **Start on Cup**: As soon as a recognized cup or portafilter lands on the load cell (≈50 g delta inside a 2 s window), the active profile tars and begins grinding automatically. Ideal when dosing cups dock directly under the chute.
- **Return on Removal**: When the cup weight drops away after completion, the grinder exits the results screen and returns to Ready. Useful for keeping the workflow hands-free between shots.

Both automation settings rely on the same smoothed weight deltas used for flow detection, so no extra calibration is required. Leave them disabled if you prefer manual control or experience false triggers with lighter accessories.

---

## 🔵 Bluetooth Connectivity

Bluetooth is on by default and stays on — there is no inactivity timer, so a client can connect at any time without a trip to the menu. It can be configured in **Menu → Bluetooth**: the *Enabled* toggle turns the radio off until the next reboot, and the *Startup* toggle (on by default) controls whether it comes back up at boot. Turn both off for a permanently offline grinder. The blue Bluetooth symbol in the top-right corner indicates when active. Bluetooth enables wireless firmware updates via BLE OTA, grind data export and analytics, and device management. Grind session logging is on by default and can be toggled under **Menu → Logs & Data**; cancelled grinds are never saved, and the oldest sessions are purged automatically when flash space runs low.

---

## 🔍 Diagnostic Report

Generate a comprehensive diagnostic report from your device for troubleshooting or attaching to GitHub issues. The report includes firmware version, system health metrics, load cell diagnostics, and all compile-time parameters.

### Report Contents

- **Firmware Information**: Version, build number, git commit, branch, and build timestamp
- **System Runtime**: Uptime, CPU frequency, heap memory usage, flash size, and driver type
- **Runtime Diagnostics**:
  - Load cell calibration status and factor
  - Noise levels (standard deviation in grams and ADC units)
  - Noise acceptability assessment
  - Motor response latency (default or auto-tuned value)
- **Compile-Time Parameters**: Profile defaults, weight/time ranges, screen settings, auto-grind thresholds, and all user-configurable constants

### Access Methods

**Web Flasher (Recommended):**
1. Visit the [Web Flasher Tool](https://coffeegrinder.preetpatel.com)
2. Navigate to the **Diagnostics** tab
3. Click "Connect & Get Diagnostics"
4. Copy to clipboard or download the report as a text file

**Command Line:**
```bash
# Display report in terminal
python3 tools/grinder.py diagnostics

# Save report to file
python3 tools/grinder.py diagnostics --save diagnostic-report.txt
```

**When to Use:**
- Reporting bugs or issues on GitHub (attach the report to your issue)
- Verifying calibration status and noise levels
- Checking motor latency settings after auto-tune
- Confirming firmware version and compile-time parameters
- General troubleshooting and system health assessment

---

## 📊 Analytics & Data Export

Grind session logging is **on by default** (toggle under **Menu → Logs & Data**), so every completed grind is ready to analyze — cancelled grinds are never saved, and the oldest sessions are purged automatically when flash space runs low (roughly 100+ sessions fit).

### Analyze in the Browser (No Local Tools)

The [Web Flasher Tool](https://coffeegrinder.preetpatel.com)'s **Analytics** tab pulls grind sessions, system info, and the diagnostics report straight from the grinder over Web Bluetooth (Chrome/Edge) and renders the full analysis dashboard in the browser — single-session phase charts, vibration/FFT analysis, session-overlay comparison, multi-session statistics, long-term trends with a burr-wear odometer, and the Device Health view. Data is cached in the browser between visits and can be exported/imported as JSON for sharing.

[<img src="../media/analytics.png" alt="Analytics — single-session analysis" width="49%">](../media/analytics.png) [<img src="../media/analytics-health.png" alt="Analytics — device health snapshot" width="49%">](../media/analytics-health.png)
[<img src="../media/analytics-compare.png" alt="Analytics — aligned session comparison" width="49%">](../media/analytics-compare.png) [<img src="../media/analytics-trends.png" alt="Analytics — long-term trends and burr-wear odometer" width="49%">](../media/analytics-trends.png)

### Launch Interactive Dashboard
```bash
# Pull grind data + system info + diagnostics over one BLE connection,
# then launch the Streamlit dashboard (Device Health view shows the snapshot)
python3 tools/grinder.py analyze

# Or view reports from existing data
python3 tools/grinder.py report
```

### Available Tools
```bash
python3 tools/grinder.py --help          # Show all available commands
python3 tools/grinder.py scan            # Scan for BLE devices
python3 tools/grinder.py connect         # Connect to grinder device  
python3 tools/grinder.py debug           # Stream live debug logs
python3 tools/grinder.py info            # Get device system information
python3 tools/grinder.py export          # Export grind data to database
```

### Tools Directory Structure
- **`grinder.py`**: Cross-platform Python tool for all operations (build, upload, analyze)
- **`ble/`**: BLE communication tools and OTA update system
- **`streamlit-reports/`**: Interactive data visualization and analytics
- **`database/`**: SQLite database management for grind session storage

---

## 🧠 Algorithm Details

### Grinding Algorithm

The system uses a **zero-shot learning algorithm** requiring no prior knowledge or manually tuned variables. It instantly adapts to changes in temperature, humidity, grinding coarseness, bean type, and hardware characteristics.

**Multi-Phase Approach:**

1. **Initialization & Taring Phase**
   - Automatic tare on grind button press
   - 60-second timeout from grind start to completion (time waiting on the purge prompt is excluded)
   - Noise-adaptive settling detection

2. **Grinder Saturation Phase** (Weight mode only)
   - Saturates the grinder before main grind for accurate latency detection
   - Configurable amount: 0.1g-5.0g (default 1.0g)
   - **Prime mode**: Keeps coffee, continues immediately after settling
   - **Purge mode**: Asks whether to empty the cup, and continues only once the cup is back on the scale
   - Logging and chart updates disabled during purge confirmation

3. **Predictive Phase**
   - Learns flow rate and motor-to-cup latency (relay + motor inertia + burr spin-up)
   - Predicts when to stop motor based on measured flow and coast characteristics
   - Target: barely undershoot target weight (overshoot is unrecoverable)
   - Uses runtime-configurable motor response latency (30-200ms, default 50ms)

4. **Pulse Correction Phase**
   - Conservative pulse duration calculation using 95th percentile flow rate
   - Closed-loop flow feedback: each pulse's settled yield re-derives the flow
     estimate for the next pulse (sanity-clamped), so a mis-estimated rate is
     corrected after one pulse instead of persisting all session
   - Cross-session pulse gain: the ratio of measured to predicted pulse flow is
     learned as a slow EWMA (~5-grind memory, clamped to 0.5-2.0, persisted in
     NVS) and seeds the first pulse of every grind - the ratio is dimensionless,
     so it survives bean and grind-setting changes that shift absolute flow
   - Bounded pulses respect hardware-specific motor response latency
   - Pulses range from motor latency minimum to latency + 225ms maximum
   - Mechanical instability detection (3+ sudden weight drops triggers diagnostic)
   - Repeats until target ± tolerance reached

5. **Additional Top-Up Pulses (weight and time mode)**
   - Dedicated `TIME_ADDITIONAL_PULSE` phase for post-completion grinding
   - 100ms fixed pulse duration, delivered by hardware RMT so the timing is exact
   - Split-button UI: OK + PULSE buttons on completion screen
   - The phase is held until the scale settles, so the displayed weight and the final weight
     include the full pulse yield and a second tap cannot land before the first is measured
   - Not captured in the stored session log: the session is finalized when the grind first
     reaches `COMPLETED`, so the logged final weight excludes any top-up pulses

**Motor Response Latency Model:**

The motor response latency represents the physical system lag between relay activation and grounds production. This value is hardware-specific and accounts for:
- Relay closure time (solid-state vs mechanical relays)
- Motor inertia (110V vs 220V motors)
- Burr spin-up characteristics (different grinder models/designs)

The latency value is automatically calibrated via **Auto-Tune Motor Response** (Menu → Tune Pulses) using binary search with statistical verification, or uses a safe 50ms default. This enables universal grinder compatibility without firmware modifications.

**Key Features:**
- Noise-resistant through multi-modal load cell measurement (instant, smoothed, filtered)
- Hardware-adaptive pulse control via runtime motor latency
- Conservative approach: undershoots target, then corrects with bounded pulses
- Mechanical instability detection with hysteresis and persistence
- 60-second grind timeout protection with user acknowledgment requirement

---

## ❓ Frequently Asked Questions

**Will this modification work on grinders other than the Eureka Mignon Specialita?**

See the comprehensive **[Grinder Compatibility Matrix](GRINDER_COMPATIBILITY.md)** for detailed compatibility information across different grinder models, including confirmed compatible models, adaptation requirements, and installation methods.

**Can I use this to grind directly into a portafilter instead of a dosing cup?**

Yes, but requires modifications: use 1kg load cell (vs 0.3kg) for better accuracy with heavier portafilters. Design and 3D print custom portafilter holder mounting to load cell. The dosing cup holder design serves as reference for portafilter adapter.

---

## 🔧 Troubleshooting

For common build and setup issues, see **[TROUBLESHOOTING.md](TROUBLESHOOTING.md)**.

---

For additional support, refer to the project repository issues section, but please note that support availability is limited as mentioned in the project status.

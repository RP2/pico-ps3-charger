# PS3 Pico Charger

DualShock 3 / Sixaxis controller charger using a Raspberry Pi Pico.

The PS3 controller won't charge from a dumb 5V source — it requires a USB host handshake (RESET, SET_ADDRESS, GET_DESCRIPTOR) before it enables its charging circuit. This firmware provides that handshake using Pico-PIO-USB and TinyUSB.

> **⚠️ This firmware has been tested on physical hardware but may still have edge cases.** See [Testing Checklist](#testing-checklist) for what's been verified.

## Wiring

```
Pico GP0  ───────────► D+     ┐
Pico GP1  ───────────► D-     │  USB-A Female Connector
Pico VBUS ───────────► VBUS   │  (solder to breakout board)
Pico GND  ───────────► GND    ┘
```

- **22Ω series resistors** on D+ and D- are optional for short wire runs (under ~10cm). They improve signal integrity on longer runs but are not required for direct soldered connections.
- **VBUS** comes from the Pico's micro-USB port (5V from your wall charger)
- **No pull-up resistor needed** on D+ — the DS3 provides its own
- Plugging in a non-DS3 USB device won't harm anything, but it won't do anything useful either

### Parts

| Part                    | Qty | Notes                              |
| ----------------------- | --- | ---------------------------------- |
| Raspberry Pi Pico       | 1   | Any Pico variant works             |
| USB-A female connector  | 1   | Panel-mount or breakout board      |
| 22Ω resistor            | 2   | Optional for short wire runs       |
| Micro-USB cable         | 1   | For power from wall adapter        |
| 5V wall adapter         | 1   | ≥1A recommended                    |

### Using a Waveshare RP2040-Zero

The RP2040-Zero works with the same wiring (5V, GND, GP0 = D+, GP1 = D-, all on the board's edge pads). It has no plain LED on GP25, only a WS2812 RGB LED on GP16. Build for it with the Pico SDK board definition, which selects the right LED driver:

```bash
cmake -DPICO_BOARD=waveshare_rp2040_zero ..
```

On the Zero the status LED is a dim green WS2812 instead of the green LED on GP25 of a Pico. The default board (`pico`) is unchanged and still uses the plain LED on GP25. On other boards the LED backend follows the SDK board header: `PICO_DEFAULT_WS2812_PIN` gives a WS2812, `PICO_DEFAULT_LED_PIN` a GPIO LED, and a board with neither simply has no status LED.

## LED States

| Pattern           | Meaning                            |
| ----------------- | ---------------------------------- |
| Solid ON          | Controller connected and charging  |
| Slow blink (1 Hz) | Powered on, waiting for controller |
| Off               | Deep sleep (power saving mode)     |

After 5 seconds with no controller connected, the Pico enters XOSC dormant deep sleep (~2 mA). Plugging a DS3 into the USB-A port causes its D+ pull-up to wake the Pico, which then reboots into a fresh boot and enumerates the controller — LED turns solid ON and charging begins.

## Flashing

1. Hold **BOOTSEL** on the Pico
2. Plug into computer via micro-USB
3. Release BOOTSEL — Pico mounts as a USB drive
4. Copy `ps3-pico-charger.uf2` to the drive
5. Pico reboots with the new firmware

## Building from Source

You need the Pico SDK cloned separately (it's not included in this repo). The commands below pin Pico SDK 2.1.1 to match CI. If `PICO_SDK_PATH` is unset and no local SDK is found, `pico_sdk_import.cmake` clones the 2.1.1 tag, and `CMakeLists.txt` rejects any other SDK version. `CMakeLists.txt` pins pico-extras to the matching `sdk-2.1.1` tag and Pico-PIO-USB to `0.7.2`, so local and CI builds resolve the same versions.

### Arch Linux

```bash
sudo pacman -S cmake arm-none-eabi-gcc arm-none-eabi-newlib git python3

git clone --depth 1 --branch 2.1.1 --recurse-submodules https://github.com/raspberrypi/pico-sdk.git ~/pico-sdk
git clone https://github.com/RP2/pico-ps3-charger.git
cd pico-ps3-charger
mkdir build && cd build
export PICO_SDK_PATH=~/pico-sdk
cmake ..
make
```

### Ubuntu / Debian

```bash
sudo apt install cmake gcc-arm-none-eabi libnewlib-arm-none-eabi \
                 libstdc++-arm-none-eabi-newlib python3 git

git clone --depth 1 --branch 2.1.1 --recurse-submodules https://github.com/raspberrypi/pico-sdk.git ~/pico-sdk
git clone https://github.com/RP2/pico-ps3-charger.git
cd pico-ps3-charger
mkdir build && cd build
export PICO_SDK_PATH=~/pico-sdk
cmake ..
make
```

### macOS

```bash
brew install cmake gcc-arm-embedded

git clone --depth 1 --branch 2.1.1 --recurse-submodules https://github.com/raspberrypi/pico-sdk.git ~/pico-sdk
git clone https://github.com/RP2/pico-ps3-charger.git
cd pico-ps3-charger
mkdir build && cd build
export PICO_SDK_PATH=~/pico-sdk
cmake ..
make
```

The build produces `ps3-pico-charger.uf2` — the only file needed for flashing.

### Prebuilt firmware from CI

Every pull request and manual run builds UF2s for the `pico` and `waveshare_rp2040_zero` boards. Open the run under **Actions → build**, download the artifact for your board, and flash the `.uf2` inside. Each run also prints the SHA-256 of every UF2 in its job summary.

Pushing a `vX.Y.Z` tag (for example `git tag v1.3.0 && git push origin v1.3.0`) runs the `release` workflow: it builds both boards and publishes a GitHub release with a UF2 per board plus a `SHA256SUMS` file. Tags with a suffix such as `v1.2.0-rc.1` are marked as pre-releases. You can also run the `release` workflow manually from the Actions tab and enter an existing tag.

## How It Works

1. Pico boots, sets clock to 120 MHz (required by PIO-USB)
2. Initializes PIO-USB on GP0/GP1 and TinyUSB host stack, then always performs a forced USB bus reset. The controller may already be connected at this point (cold boot with the controller plugged in, or wake from sleep), in which case TinyUSB would never see a connect edge.
3. LED blinks slowly while waiting for a controller. If a device pulls the bus high but does not enumerate (for example a DS3 that is not ready yet right after power-up), the enumeration is retried every 2 seconds. If it still fails after 5 seconds, the Pico reboots via the watchdog and tries again instead of going to sleep.
4. If no controller is connected after 5 seconds (D+ and D- both low), the Pico enters XOSC dormant deep sleep (~2 mA). D+ (GP0) is configured as a wake pin with an internal pulldown and wakes on a high level, so a controller that is already attached wakes it immediately.
5. When a DS3 is plugged into the USB-A port, its internal 1.5 kΩ pull-up brings D+ high, waking the Pico.
6. On wake, clocks are restored and a watchdog reboot triggers a fresh boot.
7. The booted firmware performs the forced USB bus reset (step 2), then TinyUSB enumeration proceeds:
   - USB RESET (SE0 for ~100 ms, as held by the firmware)
   - SET_ADDRESS (assigns device address)
   - GET_DESCRIPTOR (reads device descriptor)
8. DS3 sees a valid USB host and enables charging — LED turns solid ON
9. If the controller is unplugged, LED resumes blinking for 5 seconds, then the Pico returns to deep sleep

## Architecture

| Component    | Role                                           |
| ------------ | ---------------------------------------------- |
| Pico SDK     | Build system & HAL                             |
| TinyUSB      | USB host stack (host-only, zero class drivers) |
| Pico-PIO-USB | Bit-banged USB host on GPIO pins               |

The firmware uses TinyUSB in host-only mode with **all class drivers disabled** (no HID, CDC, MSC). We only need the enumeration handshake — no data communication with the controller.

## Troubleshooting

| Symptom                                | Likely Cause                | Fix                                                                  |
| -------------------------------------- | --------------------------- | -------------------------------------------------------------------- |
| LED never turns on                     | PIO-USB not initializing    | Check that GP0/GP1 are connected correctly (D+ on GP0, D- on GP1)    |
| LED blinks but never goes solid        | DS3 not enumerating         | Check solder joints on D+/D-, try adding 22Ω series resistors        |
| Controller plugged in but not charging | Enumeration failing         | Try a different USB cable between Pico and wall adapter              |
| Pico gets hot                          | Short circuit on D+/D-      | Check for solder bridges between D+ and D- or to VBUS/GND           |

## Testing Checklist

- [x] Compiles without errors
- [x] Pico boots and LED blinks (no controller connected)
- [x] DS3 controller charges when plugged in
- [x] LED turns solid ON when controller is connected
- [x] RP2040-Zero (`-DPICO_BOARD=waveshare_rp2040_zero`): the WS2812 LED blinks green while waiting, is solid green while the controller is connected and dark in deep sleep
- [x] Default `pico` board still uses the GP25 LED
- [x] LED returns to slow blink when controller is disconnected
- [x] Pico enters deep sleep 5 seconds after controller disconnects (LED off)
- [x] Plugging a DS3 into the USB-A port wakes the Pico from deep sleep
- [x] Controller charges after wake from deep sleep
- [x] Controller charges when unplugged and re-plugged during normal operation
- [x] Controller already plugged in, then power applied (cold boot): charges every time, after 0 to 2 automatic retries per boot; if it still fails at 5 s the Pico reboots and tries again (before this change it often needed several power cycles)
- [ ] Works reliably with 22Ω series resistors on D+/D-
- [ ] Works reliably with longer wire runs (>10cm)

## License

This project is licensed under the [MIT License](LICENSE).

The compiled firmware includes third-party code (Pico SDK, pico-extras, TinyUSB, Pico-PIO-USB); the RP2040-Zero build also includes a WS2812 PIO program derived from pico-examples. See [NOTICE](NOTICE) for attribution and license details.

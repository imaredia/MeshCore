# Attaky Pocket Pager 6X • MeshCore 1.19.0 Enhanced • CairnOS and MeshCore controls

Community test build for the Attaky Core ESP32-S3-WROOM-1U-N16R8 and Pager LoRa-GPS 1.9 with E22-900M30S (1.8 V TCXO, GPIO15 RXEN). Check the hardware and radio band before using. The Pocket Pager 6X comes in two bands. This build uses Attaky's 915 MHz hardware settings and US/Canada preset (910.525 MHz, SF7, BW 62.5 kHz, CR 4/5, 10 dBm driver setting). Saved preferences may override defaults. Use only with a matching antenna and permitted local settings. The device can advertise on boot.

## Enhanced Edition • 915 MHz

The firmware includes Bluetooth and a Wi-Fi station client. It does not create a hotspot. No network credentials are included in this package.

### App commands

Connect to the pager in CairnOS and use its local command line. In MeshCore open Settings → Extra Tools → Command Line. Use the main device settings rather than a contact's remote command line. Run one command at a time, using lowercase names. If the app shows old data, reconnect and run `get custom`.

| Control | Read | Example change |
|---|---|---|
| Buzzer | `get buzzer` | `set buzzer off` |
| Vibration | `get vibration` | `set vibration on` |
| RGB notifications | `get rgb` | `set rgb on` |
| Screen drive | `get brightness` | `set brightness 25` |
| GPS | `get gps` | `set gps off` |
| Home Wi-Fi | `get wifi` | `set wifi on` |

The five switches accept on or 1 and off or 0. The custom variable list reports 1 and 0. The companion CLI returns on and off. Brightness accepts whole numbers from 1 through 100 without a percent sign. A sleeping screen uses the new value at wake. Brightness resets to 100 on restart. The five switches are saved.

Changing the Wi-Fi setting restarts the pager after a short delay. If Wi-Fi is off, reconnect over Bluetooth to enable it or hold BOOT. Wi-Fi reports whether the saved network is enabled. Use the BOOT screen to check its actual connection and IP. This update adds firmware commands, not new app menus.

### Manual brightness

Use the front Down and Up buttons. Steps are 5 percentage points above 10% and 1 point below it. Percentages refer to the PWM drive setting. The lowest selectable level is 1%. Actual light output varies. Test in your usual lighting. Each change takes effect immediately and stays until the next adjustment or reboot. No confirmation or timeout. Hold Up to restore 100%. Hold Down to return to 80%. Reboot starts at 100%. Automatic dimming is off.

### Vibration

In the connected MeshCore app open Settings → Extra Tools → Command Line. Run one command per line.

- `get vibration` shows the saved mode.
- `set vibration off` disables vibration without changing sounds or RGB.
- `set vibration on` enables one 250 ms pulse per direct or channel message. Overlapping pulses are merged.
- `test vibration` requests a single pulse if enabled.

These are custom commands for this firmware. Clients with a custom variable editor can also use `vibration` with 1 for on and 0 for off. BOOT opens the device information screen with the Vibe status. L1 returns home. Changes to vibration persist across reboot.

### Message sounds

The first boot with sound support sets the buzzer to muted. The MeshCore app v1.51.0 or later supports Buzzer Alerts in Notification Settings. Reconnect if needed. Triple-click L1 to toggle it directly. Both use the same saved preference. A muted icon appears on the home screen. Direct and channel texts have different chimes even with the phone connected. MeshCore also uses the buzzer for some confirmation tones. Startup and shutdown tones are disabled. RGB alerts remain independent. This build uses the Pager piezo on GPIO40. The vibration motor uses AW9523 P14. No separate speaker driver is included.

Companion CLI commands are `get buzzer`, `set buzzer on`, and `set buzzer off`.

### Connect at home

1. Plug a USB data cable into the Core above the screen. Close serial monitors. On a Mac with Python 3, open Setup-Pager-WiFi.command in Terminal. If necessary run `python3 Setup-Pager-WiFi.command` in the extracted directory.
2. Enter the exact name of a trusted 2.4 GHz network and its passphrase (8–63 bytes). Input is hidden for the password. The pager stores these details in its preferences and restarts. Keep future flash backups private.
3. Tap BOOT to check the IP address. Use it with port 5000 in a compatible MeshCore TCP client. This is a companion connection, not a webpage or internet relay. The TCP service does not require login. Other clients on your network may access your pager. Avoid public networks and port forwarding. Disconnect the phone app before controlling the pager through another client.
4. Hold BOOT for about a second to switch Wi-Fi off or on. This saves the setting and restarts the pager. Run setup again to change networks.

### Controls

Facing the screen, the top buttons from left to right are L1, BOOT, Power, R1.

| Button | Tap | Hold |
| --- | --- | --- |
| L1 | Home | Mute or restore RGB alerts |
| BOOT | Show or hide device info | Toggle configured Wi-Fi and restart |
| Power | Screen sleep or wake | Hardware power on or off (about 2 seconds) |
| R1 | Send a local zero-hop advert while awake | Toggle GPS |
| Up | Increase brightness | Restore original full backlight |
| Down | Decrease brightness | Return to 80% drive |
| Left, Right, Center | Original navigation and selection | Original MeshCore behavior |

Double-tap L1 to lock. To unlock, double-tap L1 and press the front center button within three seconds. With the display asleep, tap R1 once to wake before sending. An advert follows your current MeshCore location-sharing setting. GPS reception depends on sky visibility. The TX value is the configured driver setting, not measured output power.

The information screen shows firmware version, battery, Bluetooth, Wi-Fi, IP, GPS satellites, frequency, transmit setting and RGB status. The most recent fix can supply the satellite count. Brightness starts at full on reboot. Automatic dimming remains disabled. The RGB preference survives reboot. Blue indicates a Bluetooth connection, green a channel message, purple a direct text and red low charge at 15% or less. The right power LED is unchanged.

## Build from source

Use PlatformIO Core 6.2.0 with the following commands.

```sh
git clone --branch v1.19.0-Attaky-Enhanced.1 --depth 1 https://github.com/imaredia/MeshCore.git
cd MeshCore
pio run -e attaky_core_companion_ble
```

The application image is `.pio/build/attaky_core_companion_ble/firmware.bin`. The release also includes a standalone patch for upstream companion-v1.19.0. The published branch already contains those changes.

Upstream commit a2921870ce519bc05db29e1a8aa6d717ba19624c. Board files and button/display changes come from https://github.com/Attaky-Module/MeshCore at f725db38a5cbab1aec66cdd4ae137b1daddd0cad. The patch adapts the display SPI conditions, companion UI paths, UI task initialization and GPS driver setup. The companion_ble target includes both Bluetooth and Wi-Fi in this edition.


## Installation limits

The release binary is an **application-only update** for an existing compatible 16 MB installation with app0 active at `0x10000`. Never write it at zero. Verify the active slot, partition layout and hardware before flashing. Back up your device first. Do not use this file for a blank device or an 868 MHz board. No bootloader or partition table is included.

Tested on one 915 MHz pager. All six controls were exercised over the TCP companion protocol. Full coverage in both iPhone apps and compatibility with other hardware revisions remain unverified.

### Display update

This build draws the 320 × 240 image into PSRAM and compares it with the previous frame before writing changed spans to the LCD. An identical frame causes no panel write. Wake from sleep and initial startup still require a full frame. Automatic dimming remains off. The existing screen timeout is unchanged.

Built using Adafruit GFX 2.0.1. This version supports the external buffer constructor for GFXcanvas16. If PSRAM is unavailable, the display falls back to the original drawing mode.

# Browser installer

Install from **https://raynerd.co.uk/mesh-pilot/** in desktop Chrome or Edge.
Connect the supported **display**, not the Heltec. The radio stays on MeshCore
companion firmware. Choose the exact display and installation type before
opening ESP Web Tools. No USB port is selected or written automatically.

- `e32r28t`: tested 2.8-inch E32R28T, ILI9341/V, XPT2046 resistive touch.
- `esp32_035`: tested 3.5-inch ESP32-035, ST7796, XPT2046 resistive touch.

Both have 4 MB flash. These are not capacitive 035C builds. The ESP32 module
name cannot identify display wiring.

For an existing Mesh Pilot installation, **Update** writes only the application
at `0x10000`. Leave **Erase device unchecked** to preserve NVS pairing, Wi-Fi,
calibration and the saved-message filesystem. **First install** supplies the
bootloader, partition table, OTA initialisation and application separately at
`0x1000`, `0x8000`, `0xe000` and `0x10000`. A deliberate clean erase removes
previous software settings and data. Manual ZIPs include INSTALL.txt and hashes.

## Preparing a release

Use the three images from each successful tagged GitHub Actions artifact,
in directories named `e32r28t` and `esp32_035`. Use `boot_app0.bin` from the same
Arduino-ESP32 framework version. With esptool 5.x installed:

```text
python tools/package_web_firmware.py --inputs CLEAN_ARTIFACTS --boot-app FRAMEWORK_BOOT_APP0 --output PUBLIC_DOWNLOADS --version 0.28.1
```

The packager validates the expected partition layout and image sizes, patches
the bootloader for DIO / 80 MHz / 4 MB using esptool, then splits it again.
The application is byte-identical to CI. No merged padding image, NVS,
credentials, history or connected-device dump is published. Manifests explicitly
offer the erase choice and disable Improv setup waiting; Mesh Pilot is configured
on the touchscreen. Version directories are immutable. Publish a complete new
version directory and update the page version/links together after validation.

The initial v0.28.1 website packages come from successful tag workflow
47000581648, source commit d4f7ef7c34d9dbc2145455aad547ede8df79d003.
Both GitHub artifact SHA-256 digests were checked before packaging.
Website publication does not automatically follow firmware tags yet.

Page layout, all four board/mode manifest choices, installer-module loading,
public image hashes and site links were checked. No physical browser flash is
claimed as part of website publication; the application was previously verified
by the normal USB firmware update and device checks.

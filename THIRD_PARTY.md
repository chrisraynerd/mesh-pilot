# Dependencies and protocol references

Mesh Pilot's application source is licensed under MIT. Dependencies retain their
own licences and notices. PlatformIO downloads them; their source is not vendored
in this repository.

- TFT_eSPI 2.5.43: https://github.com/Bodmer/TFT_eSPI (see its licence notices).
- XPT2046_Touchscreen, pinned commit in platformio.ini:
  https://github.com/PaulStoffregen/XPT2046_Touchscreen (MIT).
- NimBLE-Arduino 1.4.3: https://github.com/h2zero/NimBLE-Arduino (Apache-2.0
  and the notices for included components).
- Arduino-ESP32 / Espressif framework and bundled mbedTLS retain their respective
  licences. See https://github.com/espressif/arduino-esp32 and its third-party notices.

The application implements the MeshCore companion protocol independently.
Protocol/reference source: https://github.com/meshcore-dev/MeshCore.
No WADAMESH source is used. Mesh Pilot is an independent project and is not an
official MeshCore product.

- ArduinoJson 6.21.5: https://github.com/bblanchon/ArduinoJson (MIT).
- ESP_SSLClient (commit pinned in platformio.ini) and its bundled BearSSL:
  https://github.com/mobizt/ESP_SSLClient (MIT; included components retain their notices).
- ISRG root certificates from https://letsencrypt.org/certs/gen-y/root-ye.pem and
  https://letsencrypt.org/certs/gen-y/root-yr.pem, embedded for HTTPS verification.
- Weather data: Open-Meteo, https://open-meteo.com/ (attribution in replies).

- The 3.5-inch renderer uses FreeSans9pt7b and FreeSans12pt7b glyph data bundled with TFT_eSPI,
  originating in the Adafruit GFX Free Fonts collection / GNU FreeFont.
  The font source and notices remain with that dependency:
  https://github.com/Bodmer/TFT_eSPI/tree/v2.5.43/Fonts/GFXFF
  and https://www.gnu.org/software/freefont/ .

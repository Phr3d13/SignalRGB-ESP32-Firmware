# SignalRGB ESP32 Firmware

## Features
- WiFi provisioning (add SmartConfig or captive portal)
- WS2812B LED control (GPIO 18 by default)
- Ready for SignalRGB UDP commands

## Build Instructions
1. Install [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/get-started/index.html)
2. Open ESP-IDF terminal in this folder
3. Run:
   ```
   idf.py menuconfig
   idf.py build
   idf.py flash
   idf.py monitor
   ```

## Next Steps
- Implement WiFi provisioning (SmartConfig/captive portal)
- Implement UDP server for SignalRGB
- Implement WS2812B data send function

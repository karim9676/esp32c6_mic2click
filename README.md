# Mic 2 Click + ESP32-C6 (ADC DMA + I²C + TCP audio)

Streams 16-bit PCM audio from a MikroE **Mic 2 Click** to a TCP server over Wi-Fi.
- I²C master controls **AD5171** digital pot (preamp gain)
- **ADC continuous (DMA)** captures audio from **AN** pin
- TCP client sends raw PCM; host script saves **WAV**

## Hardware
- ESP32-C6 DevKit
- Mic 2 Click (MIKROE-3445)

### Wiring
| Mic2 Click | ESP32-C6 |
|------------|----------|
| 3V3        | 3V3      |
| GND        | GND      |
| **AN**     | **GPIO0** (ADC1_CH0) |
| SDA        | GPIO8    |
| SCL        | GPIO9    |

> If your board uses a 32 kHz crystal on GPIO0, use **GPIO1 (ADC1_CH1)** instead.

## Build (ESP-IDF v5.5+)
```bash
. $HOME/esp/v5.5.1/esp-idf/export.sh
idf.py set-target esp32c6
idf.py menuconfig     # Mic2 TCP Settings: SSID/PASS, Server IP/Port, ADC pins, gain
idf.py build flash monitor


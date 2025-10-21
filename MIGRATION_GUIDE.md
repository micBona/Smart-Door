# Guida Migrazione da ESP32 a Raspberry Pi

Questa guida spiega come migrare dal sistema ESP32 Arduino al nuovo sistema Raspberry Pi Python.

## Differenze Principali

### Hardware

| Componente | ESP32 | Raspberry Pi Zero |
|------------|-------|-------------------|
| CPU | Dual-core 240MHz | Single-core 1GHz |
| RAM | 520KB SRAM | 512MB |
| Storage | 4MB Flash | MicroSD (8GB+) |
| GPIO | 34 pin | 40 pin |
| Camera | Tramite connettore speciale | CSI o USB |
| WiFi | Integrato | Zero W: integrato, Zero: USB dongle |
| RS485 | UART nativo | UART nativo (/dev/serial0) |
| I2C | Wire library | /dev/i2c-1 |

### Software

| Aspetto | ESP32 Arduino | Raspberry Pi Python |
|---------|---------------|---------------------|
| Linguaggio | C/C++ | Python 3 |
| Framework | Arduino + FreeRTOS | Linux + systemd |
| IDE | Arduino IDE / PlatformIO | Qualsiasi editor |
| Deploy | Upload via USB | SSH / Git |
| Debug | Serial Monitor | SSH + journalctl |
| Aggiornamenti | Ricompilazione + upload | Git pull + restart |

## Mapping Hardware

### Pin Mapping

#### RTC DS3231 (I2C)

ESP32:
```cpp
#define I2C_SDA 13
#define I2C_SCL 12
Wire.begin(I2C_SDA, I2C_SCL);
```

Raspberry Pi:
```python
# Pin fisici
# SDA -> Pin 3 (GPIO 2)
# SCL -> Pin 5 (GPIO 3)
# Automaticamente configurato su /dev/i2c-1
bus = SMBus(1)
```

#### RS485 (UART)

ESP32:
```cpp
#define rs485En 4
Serial.begin(250000);  // UART0
pinMode(rs485En, OUTPUT);
```

Raspberry Pi:
```python
# DE/RE -> GPIO 4 (Pin 7)
# TX -> GPIO 14 (Pin 8)
# RX -> GPIO 15 (Pin 10)
serial = serial.Serial('/dev/serial0', 250000)
GPIO.setup(4, GPIO.OUT)
```

#### Camera

ESP32:
```cpp
ESP32QRCodeReader reader(CAMERA_MODEL_AI_THINKER);
reader.setup();
reader.beginOnCore(1);
```

Raspberry Pi:
```python
# Camera CSI o USB
camera = cv2.VideoCapture(0)
camera.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
camera.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)
```

## Mapping Funzioni

### Crittografia

ESP32:
```cpp
#include "mbedtls/cipher.h"
mbedtls_cipher_context_t ctx;
mbedtls_cipher_init(&ctx);
mbedtls_cipher_setup(&ctx, ...);
mbedtls_cipher_update(&ctx, input, len, output, &olen);
```

Raspberry Pi:
```python
from Crypto.Cipher import AES
from Crypto.Util.Padding import pad, unpad

cipher = AES.new(key, AES.MODE_CBC, iv)
encrypted = cipher.encrypt(pad(data, AES.block_size))
```

### RTC

ESP32:
```cpp
#include "RTClib.h"
RTC_DS3231 rtc;
DateTime now = rtc.now();
int year = now.year();
int month = now.month();
```

Raspberry Pi:
```python
from smbus2 import SMBus
bus = SMBus(1)
data = bus.read_i2c_block_data(0x68, 0x00, 7)
# Conversione BCD -> int
```

### EEPROM → JSON Config

ESP32:
```cpp
#include <EEPROM.h>
#define EEPROM_SIZE 96
EEPROM.begin(EEPROM_SIZE);
int value = EEPROM.read(0);
EEPROM.write(0, new_value);
EEPROM.commit();
```

Raspberry Pi:
```python
import json

with open('config.json', 'r') as f:
    config = json.load(f)

value = config['system']['gate_id']
config['system']['gate_id'] = new_value

with open('config.json', 'w') as f:
    json.dump(config, f)
```

### Threading

ESP32:
```cpp
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

xTaskCreate(
    my_task,
    "TaskName",
    4096,      // Stack size
    NULL,      // Parameters
    1,         // Priority
    NULL       // Handle
);
```

Raspberry Pi:
```python
import threading

def my_task():
    while True:
        # Task code
        time.sleep(1)

thread = threading.Thread(target=my_task, daemon=True)
thread.start()
```

### Web Server

ESP32:
```cpp
#include <ESPAsyncWebServer.h>
AsyncWebServer server(80);

server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html);
});

server.begin();
```

Raspberry Pi:
```python
from flask import Flask, render_template_string

app = Flask(__name__)

@app.route('/')
def index():
    return render_template_string(HTML_TEMPLATE)

app.run(host='0.0.0.0', port=80)
```

## Migrazione Dati

### 1. Backup Configurazione ESP32

```cpp
// Leggi tutti i dati dalla EEPROM
int gate_id = EEPROM.read(0);
char password[32];
for(int i = 0; i < 32; i++) {
    password[i] = EEPROM.read(1 + i);
}
char wifi_ssid[8];
for(int i = 0; i < 8; i++) {
    wifi_ssid[i] = EEPROM.read(50 + i);
}
// ... etc
```

### 2. Conversione a JSON

Crea file `config.json`:
```json
{
    "system": {
        "gate_id": 1
    },
    "network": {
        "wifi_ssid": "yourssid",
        "wifi_password": "yourpass"
    },
    "security": {
        "qr_password_hash": "YOUR_MD5_HASH"
    }
}
```

### 3. Trasferimento su Raspberry Pi

```bash
# Da PC
scp config.json pi@raspberrypi.local:/opt/qr_master/

# Su Raspberry Pi
sudo systemctl restart qr-master
```

## Procedura Migrazione Step-by-Step

### Fase 1: Preparazione (1-2 ore)

1. **Backup configurazione ESP32**
   - Annota tutti i parametri configurati
   - Salva password e chiavi
   - Documenta configurazione gate

2. **Prepara Raspberry Pi**
   ```bash
   # Installa Raspberry Pi OS Lite
   # Configura WiFi e SSH
   # Aggiorna sistema
   sudo apt update && sudo apt upgrade -y
   ```

3. **Clona repository**
   ```bash
   cd /home/pi
   git clone <your-repo> qr_master
   cd qr_master
   ```

### Fase 2: Installazione (30 minuti)

4. **Esegui installazione**
   ```bash
   chmod +x install.sh
   sudo ./install.sh
   ```

5. **Riavvia**
   ```bash
   sudo reboot
   ```

### Fase 3: Configurazione (30 minuti)

6. **Modifica configurazione**
   ```bash
   sudo nano /opt/qr_master/config.json
   ```

7. **Inserisci dati dall'ESP32**
   - gate_id
   - wifi credentials
   - password hash
   - chiavi crittografia (se cambiate)

8. **Test componenti**
   ```bash
   cd /opt/qr_master
   sudo python3 test_components.py
   ```

### Fase 4: Test Hardware (1 ora)

9. **Verifica I2C (RTC)**
   ```bash
   sudo i2cdetect -y 1
   # Dovresti vedere 0x68
   ```

10. **Verifica UART (RS485)**
    ```bash
    ls -l /dev/serial0
    # Test trasmissione
    ```

11. **Verifica Camera**
    ```bash
    raspistill -o test.jpg
    # Oppure
    vcgencmd get_camera
    ```

### Fase 5: Messa in Produzione (30 minuti)

12. **Avvio servizio**
    ```bash
    sudo systemctl start qr-master
    sudo systemctl status qr-master
    ```

13. **Verifica log**
    ```bash
    sudo journalctl -u qr-master -f
    ```

14. **Test funzionale**
    - Scansiona QR code di test
    - Verifica apertura porta
    - Controlla log accessi

## Troubleshooting Migrazione

### Problema: Camera non funziona

**ESP32 aveva:**
```cpp
ESP32QRCodeReader reader(CAMERA_MODEL_AI_THINKER);
```

**Soluzione Raspberry Pi:**
```bash
# Abilita camera
sudo raspi-config
# Interface Options -> Camera -> Enable

# Test camera
raspistill -o test.jpg

# Se USB camera
ls /dev/video*
```

### Problema: I2C non trova RTC

**ESP32 aveva:**
```cpp
Wire.begin(13, 12);  // SDA, SCL custom
```

**Soluzione Raspberry Pi:**
```bash
# Usa pin I2C standard (GPIO 2, 3)
# Abilita I2C
sudo raspi-config
# Interface Options -> I2C -> Enable

# Test
sudo i2cdetect -y 1
```

### Problema: RS485 non comunica

**ESP32 aveva:**
```cpp
Serial.begin(250000);  // UART0
```

**Soluzione Raspberry Pi:**
```bash
# Disabilita console seriale
sudo raspi-config
# Interface Options -> Serial ->
#   "Would you like a login shell..." -> No
#   "Would you like serial port..." -> Yes

# Verifica /boot/config.txt
enable_uart=1

# Riavvia
sudo reboot
```

### Problema: Prestazioni basse

**Ottimizzazioni:**
```bash
# Aumenta overclock (solo se necessario)
sudo nano /boot/config.txt
# Aggiungi:
arm_freq=1000
gpu_mem=128

# Riduci risoluzione camera in config.json
{
    "hardware": {
        "camera_resolution": [320, 240]
    }
}
```

## Differenze di Comportamento

### Boot Time

- **ESP32**: 2-3 secondi
- **Raspberry Pi**: 15-30 secondi
- **Impatto**: Nessuno per uso normale, sistema sempre acceso

### Consumo Energico

- **ESP32**: 80-160mA (0.4-0.8W)
- **Raspberry Pi Zero**: 100-200mA (0.5-1W)
- **Impatto**: Trascurabile con alimentazione di rete

### Affidabilità

- **ESP32**: Watchdog hardware, recovery automatico
- **Raspberry Pi**: systemd restart su crash, più robusto

### Aggiornamenti

- **ESP32**: Ricompilazione e upload firmware
- **Raspberry Pi**: `git pull && sudo systemctl restart qr-master`

## Vantaggi Migrazione

1. **Sviluppo più rapido**: Python vs C++
2. **Debug più semplice**: SSH + logs vs Serial
3. **Estensibilità**: Moduli Python illimitati
4. **Storage**: SD card vs 4MB flash
5. **Aggiornamenti**: Git vs ricompilazione
6. **Manutenibilità**: Codice modulare
7. **Performance**: QR scanning più veloce
8. **Robustezza**: Sistema operativo completo

## Checklist Migrazione

- [ ] Backup configurazione ESP32
- [ ] Raspberry Pi configurato e aggiornato
- [ ] Hardware collegato (RTC, RS485, Camera)
- [ ] Software installato (`install.sh`)
- [ ] Configurazione migrata (`config.json`)
- [ ] Test componenti passati
- [ ] Test funzionale completo
- [ ] Servizio systemd attivo
- [ ] Log verificati
- [ ] Sistema in produzione

## Supporto

Per problemi durante la migrazione:

1. Controlla i log: `sudo journalctl -u qr-master -f`
2. Esegui test: `sudo python3 test_components.py`
3. Verifica hardware: `sudo i2cdetect -y 1`, `ls /dev/video*`
4. Consulta README.md e OTTIMIZZAZIONI.md

La migrazione dovrebbe richiedere 3-4 ore totali, inclusi test e verifica.

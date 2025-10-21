# QR Master - Sistema di Controllo Accessi per Raspberry Pi

Sistema di controllo accessi basato su QR code, portato da ESP32 a Raspberry Pi Zero con ottimizzazioni per performance.

## Caratteristiche Principali

- **Scansione QR code** tramite camera Raspberry Pi
- **Validazione avanzata** con controlli temporali, giorni della settimana, festività
- **Comunicazione RS485** con dispositivi slave
- **RTC DS3231** per gestione orario precisa con supporto ora legale/solare
- **Crittografia AES-256-CBC** per sicurezza comunicazioni
- **Web server** integrato per configurazione
- **Architettura modulare** Python ottimizzata per Pi Zero

## Requisiti Hardware

### Master (Raspberry Pi)
- Raspberry Pi Zero / Zero W / Zero 2 W
- **Camera Module v1.3 o v2** (connessione CSI)
- Modulo RTC DS3231 (I2C)
- Convertitore RS485 (UART)
- Alimentazione 5V 2A

### Slave (ESP32)
- ESP32 Development Board
- Convertitore RS485 (UART)
- DIP switch 6 posizioni (per gate ID)
- Relè controllo porta
- Alimentazione 5V

## Connessioni Hardware

### RTC DS3231 (I2C)
- VCC → Pin 1 (3.3V)
- GND → Pin 6 (Ground)
- SDA → Pin 3 (GPIO 2)
- SCL → Pin 5 (GPIO 3)

### RS485 Converter
- VCC → Pin 2 (5V)
- GND → Pin 6 (Ground)
- TX → Pin 8 (GPIO 14 - UART TX)
- RX → Pin 10 (GPIO 15 - UART RX)
- DE/RE → Pin 7 (GPIO 4) - configurabile

### Camera Module (CSI)
- **Connessione:** Connettore CSI dedicato sulla scheda
- **Modelli supportati:** Camera Module v1.3, v2, HQ Camera
- **Cavo:** Usa il cavo flat specifico per Pi Zero (più corto)
- **Note:** Il connettore CSI è delicato, inserisci con cura
  1. Solleva il fermo nero del connettore
  2. Inserisci il cavo flat con i contatti verso la scheda
  3. Riabbassa il fermo per bloccare il cavo

## Installazione

### Prerequisiti

Prima di iniziare, assicurati di avere:
- Raspberry Pi Zero/Zero W/Zero 2 W con Raspberry Pi OS installato
- Connessione internet attiva sul Raspberry Pi
- Accesso SSH abilitato
- Hardware collegato (RTC DS3231, RS485, Camera)

### Metodo 1: Download da Repository Git (Raccomandato)

#### 1.1. Clona il Repository

```bash
# Connettiti al Raspberry Pi via SSH
ssh pi@raspberrypi.local

# Vai nella home directory
cd /home/pi

# Clona il repository (sostituisci con il tuo URL)
git clone https://github.com/tuo-username/qr_master.git qr_master

# Entra nella directory
cd qr_master
```

#### 1.2. Rendi Eseguibili gli Script

```bash
chmod +x install.sh diagnostics.sh test_components.py qr_master.py
```

#### 1.3. Esegui l'Installazione Automatica

```bash
# Lancia lo script di installazione (richiede sudo)
sudo ./install.sh
```

**Lo script installerà automaticamente:**
- ✅ Aggiornamento del sistema (apt update & upgrade)
- ✅ Tutte le dipendenze Python (da requirements.txt)
- ✅ Librerie di sistema necessarie (opencv, libzbar, i2c-tools, ecc.)
- ✅ Configurazione I2C per RTC
- ✅ Configurazione UART per RS485
- ✅ Abilitazione Camera
- ✅ Creazione servizio systemd qr-master
- ✅ Configurazione gruppi utente (gpio, dialout, i2c, video)
- ✅ Ottimizzazioni per Raspberry Pi Zero
- ✅ Copia file in /opt/qr_master

**Tempo stimato:** 5-10 minuti (dipende dalla velocità internet)

#### 1.4. Riavvia il Sistema

```bash
sudo reboot
```

Dopo il riavvio, il servizio partirà automaticamente!

### Metodo 2: Trasferimento Manuale dei File

Se non hai Git o preferisci trasferire i file manualmente:

#### 2.1. Scarica i File

Sul tuo PC, scarica tutti i file del progetto in una cartella locale.

#### 2.2. Trasferisci su Raspberry Pi

```bash
# Da PC Windows/Mac/Linux, usa SCP
scp -r /percorso/locale/Rpi_Master pi@raspberrypi.local:/home/pi/qr_master

# Oppure usa WinSCP (Windows) o FileZilla (tutti i SO)
# per trasferire graficamente la cartella
```

#### 2.3. Procedi con l'Installazione

```bash
# Connettiti via SSH
ssh pi@raspberrypi.local

# Vai nella directory
cd /home/pi/qr_master

# Rendi eseguibili gli script
chmod +x install.sh diagnostics.sh test_components.py qr_master.py

# Esegui installazione
sudo ./install.sh

# Riavvia
sudo reboot
```

### Verifica dell'Installazione

Dopo il riavvio, verifica che tutto funzioni:

```bash
# 1. Verifica stato servizio
sudo systemctl status qr-master

# Dovresti vedere: Active: active (running)

# 2. Visualizza log in tempo reale
sudo journalctl -u qr-master -f

# Premi Ctrl+C per uscire

# 3. Esegui test componenti
cd /opt/qr_master
sudo python3 test_components.py

# 4. Esegui diagnostica completa
sudo ./diagnostics.sh
```

### Cosa Fa lo Script install.sh

Lo script di installazione esegue automaticamente queste operazioni:

```bash
# 1. Aggiorna il sistema
apt-get update && apt-get upgrade -y

# 2. Installa dipendenze di sistema
apt-get install -y python3 python3-pip i2c-tools \
  libopencv-dev python3-opencv libzbar0 git

# 3. Abilita interfacce hardware
raspi-config nonint do_i2c 0      # Abilita I2C
raspi-config nonint do_serial 1   # Disabilita console seriale
raspi-config nonint do_camera 0   # Abilita camera

# 4. Installa pacchetti Python
pip3 install -r requirements.txt

# 5. Configura permessi utente
usermod -a -G gpio,dialout,i2c,video pi

# 6. Copia file in /opt/qr_master
mkdir -p /opt/qr_master
cp *.py config.json /opt/qr_master/

# 7. Crea servizio systemd
# Crea /etc/systemd/system/qr-master.service

# 8. Abilita e avvia servizio
systemctl daemon-reload
systemctl enable qr-master.service

# 9. Ottimizza configurazione
# Aumenta memoria GPU, overclock leggero
```

### Installazione Manuale (Senza Script)

Se preferisci installare manualmente senza usare lo script:

```bash
# 1. Aggiorna sistema
sudo apt-get update
sudo apt-get upgrade -y

# 2. Installa dipendenze
sudo apt-get install -y python3 python3-pip python3-dev \
  python3-smbus i2c-tools libopencv-dev python3-opencv \
  libzbar0 git vim

# 3. Installa pacchetti Python
cd /home/pi/qr_master
sudo pip3 install -r requirements.txt

# 4. Abilita interfacce
sudo raspi-config
# Interface Options -> I2C -> Enable
# Interface Options -> Serial Port -> No (login), Yes (hardware)
# Interface Options -> Camera -> Enable

# 5. Configura permessi
sudo usermod -a -G gpio,dialout,i2c,video pi

# 6. Copia file
sudo mkdir -p /opt/qr_master
sudo cp /home/pi/qr_master/*.py /opt/qr_master/
sudo cp /home/pi/qr_master/config.json /opt/qr_master/
sudo chmod +x /opt/qr_master/qr_master.py

# 7. Crea servizio systemd
sudo nano /etc/systemd/system/qr-master.service
# Copia il contenuto del servizio (vedi sotto)

# 8. Abilita servizio
sudo systemctl daemon-reload
sudo systemctl enable qr-master.service

# 9. Riavvia
sudo reboot
```

#### Contenuto del File Servizio

Crea `/etc/systemd/system/qr-master.service`:

```ini
[Unit]
Description=QR Master Access Control System
After=network.target

[Service]
Type=simple
User=root
WorkingDirectory=/opt/qr_master
ExecStart=/usr/bin/python3 /opt/qr_master/qr_master.py
Restart=always
RestartSec=10
StandardOutput=journal
StandardError=journal

[Install]
WantedBy=multi-user.target
```

## Configurazione

### File di Configurazione

Il file `config.json` contiene tutte le impostazioni:

```json
{
    "system": {
        "gate_id": 0,           // Numero porte gestite
        "boot_mode": 0,         // 0=normale, 1=configurazione
        "mac_address": ""       // Auto-rilevato
    },
    "network": {
        "wifi_ssid": "",        // SSID WiFi slave
        "wifi_password": "",    // Password WiFi slave
        "mqtt_broker": "",      // Broker MQTT
        "web_port": 80          // Porta web server
    },
    "security": {
        "aes_key": "...",       // Chiave AES (32 hex chars)
        "aes_iv": "...",        // IV AES (16 chars)
        "qr_password_hash": ""  // Hash password QR
    },
    "hardware": {
        "rs485_enable_pin": 4,  // Pin GPIO per DE/RE
        "camera_device": 0,     // ID camera
        "i2c_bus": 1,           // Bus I2C
        "rtc_address": "0x68"   // Indirizzo I2C RTC
    },
    "timing": {
        "qr_scan_delay": 50,           // ms tra scansioni
        "time_sync_interval": 900000,  // ms sync tempo (15 min)
        "access_tolerance_minutes": 15  // Tolleranza finestre orarie
    }
}
```

### Modalità di Funzionamento

#### Modalità Normale (boot_mode: 0)
Il sistema scansiona QR code e gestisce accessi.

#### Modalità Configurazione (boot_mode: 1)
Avvia un web server per configurazione. Accedi da browser a:
```
http://<ip_raspberry_pi>
```

## Utilizzo

### Gestione Servizio

```bash
# Avvia servizio
sudo systemctl start qr-master

# Ferma servizio
sudo systemctl stop qr-master

# Riavvia servizio
sudo systemctl restart qr-master

# Stato servizio
sudo systemctl status qr-master

# Visualizza log in tempo reale
sudo journalctl -u qr-master -f
```

### Esecuzione Manuale (Debug)

```bash
cd /opt/qr_master
sudo python3 qr_master.py
```

## Architettura Modulare

Il sistema è diviso in moduli specializzati:

### Master (Raspberry Pi)
- **`qr_master.py`** - Applicazione principale
- **`config_manager.py`** - Gestione configurazione e persistenza
- **`crypto_manager.py`** - Crittografia AES-256-CBC
- **`rtc_manager.py`** - Gestione RTC DS3231 e ora legale
- **`rs485_manager.py`** - Comunicazione RS485
- **`qr_scanner.py`** - Scansione QR code con camera
- **`qr_validator.py`** - Validazione QR e controlli temporali
- **`web_server.py`** - Server web configurazione

### Slave (ESP32)
- **`RS485_RX.ino`** - Firmware Arduino per ESP32
  - Ricezione comandi RS485 dal master
  - Gestione configurazione WiFi/MQTT da EEPROM
  - Gate ID configurabile tramite DIP switch (6 bit, 0-63)
  - Controllo relè per apertura porta
  - Pubblicazione eventi su MQTT
  - Sincronizzazione automatica data/ora
  - Crittografia AES-256-CBC per sicurezza
  - Task FreeRTOS per WiFi e MQTT

## Formato QR Code

### QR di Configurazione (CO)
```
CO <16_chars_wifi_credentials>
```

### QR di Accesso (P1)
```
P1<id_3chars><counter_3chars> <token_21chars> [<token_21chars> ...]
```

Ogni token contiene:
- Date validità (6 chars)
- Time slot (2 chars)
- Weekday mask (2 chars)
- Specific day (1 char)
- Flags (1 char): D=Date, T=Time, W=Weekday, H=Holiday, M=Month day
- Gate data (9 chars)

## Protocollo RS485

### Comandi Inviati dal Master

#### Sincronizzazione Tempo
```
UP<year_h><year_l><year_offset>-<month>-<day><wday><hour>:<minute><second>
```

#### Configurazione SSID
```
SS<length><ssid_data>
```

#### Configurazione Password WiFi
```
PA<length><password_data>
```

#### Configurazione Broker MQTT
```
BR<length><broker_data>
```

#### Configurazione Password QR
```
QR<qr_password>
```

#### Fine Configurazione
```
ENDC<mac_address>
```

#### Comando Apertura
```
<timestamp_8chars><gate_data_9chars><id_person_3chars>OPEN
```

Tutti i messaggi sono criptati con AES-256-CBC e convertiti in hex.

## Ottimizzazioni per Raspberry Pi Zero

Il codice include diverse ottimizzazioni specifiche per Pi Zero:

1. **Risoluzione camera ridotta** (640x480) per ridurre carico CPU
2. **FPS camera limitato** a 15 fps
3. **Conversione grayscale** delle immagini per performance
4. **Buffer camera ridotto** (1 frame)
5. **Thread separati** per scansione e sync tempo
6. **Delay ottimizzati** per ridurre uso CPU
7. **Graceful degradation** - funziona anche senza hardware opzionale

## Troubleshooting

### Camera non funziona
```bash
# 1. Verifica che la camera sia abilitata
sudo raspi-config
# Interface Options -> Legacy Camera -> Enable

# 2. Verifica che la camera sia rilevata
vcgencmd get_camera
# Dovrebbe mostrare: supported=1 detected=1

# 3. Testa la camera con acquisizione immagine
raspistill -o test.jpg -t 2000

# 4. Se non funziona, verifica la connessione fisica
# - Controlla che il cavo sia inserito correttamente
# - Verifica che i contatti siano rivolti verso la scheda
# - Assicurati che il fermo sia chiuso

# 5. Aggiungi a /boot/config.txt se necessario
echo "start_x=1" | sudo tee -a /boot/config.txt
echo "gpu_mem=128" | sudo tee -a /boot/config.txt

# 6. Riavvia
sudo reboot
```

### I2C non funziona
```bash
# Verifica I2C abilitato
sudo raspi-config
# Interface Options -> I2C -> Enable

# Verifica dispositivi I2C
sudo i2cdetect -y 1
# Dovresti vedere il DS3231 all'indirizzo 0x68
```

### RS485 non comunica
```bash
# Verifica UART abilitata
# In /boot/config.txt deve esserci:
enable_uart=1

# Verifica porta seriale
ls -l /dev/serial0
```

### Permessi negati
```bash
# Aggiungi utente ai gruppi necessari
sudo usermod -a -G gpio,dialout,i2c,video pi

# Riavvia per applicare
sudo reboot
```

## Performance

Su Raspberry Pi Zero:
- Scansione QR: ~100-200ms per frame
- Validazione QR: <10ms
- Crittografia AES: ~5ms
- CPU usage: 20-40% durante scansione continua

## Sicurezza

- Tutti i dati sensibili sono criptati con AES-256-CBC
- Password QR hashate con MD5
- Comunicazione RS485 criptata
- Validazione multi-livello degli accessi
- Controlli temporali con tolleranza configurabile

## Compatibilità

- Raspberry Pi Zero / Zero W / Zero 2 W
- Raspberry Pi 3 / 4 (con ottimizzazioni eccessive ma funzionante)
- Python 3.7+
- Raspbian Buster / Bullseye / Bookworm

## License

Portato da codice ESP32 Arduino a Python per Raspberry Pi.

## Supporto

Per problemi o domande, controlla:
1. I log del sistema: `sudo journalctl -u qr-master -f`
2. La configurazione in `/opt/qr_master/config.json`
3. Le connessioni hardware

## ESP32 Slave - Installazione e Configurazione

### Hardware ESP32 Slave

#### Componenti Richiesti
- ESP32 Development Board (qualsiasi modello con UART)
- Convertitore RS485 (MAX485 o simile)
- DIP switch 6 posizioni per Gate ID
- Modulo relè 5V per controllo porta
- Alimentazione 5V

#### Pin Configuration ESP32
```
GPIO 16  → RS485 RX (Serial2)
GPIO 17  → RS485 TX (Serial2)
GPIO 18  → RS485 DE/RE (Direction control)
GPIO 21  → Relè controllo porta
GPIO 19  → LED status (opzionale)
GPIO 14,27,26,25,33,32 → DIP switch (6 bit per Gate ID)
```

#### Schema Connessioni
```
ESP32          RS485 Module
GPIO16  ────→  RO (Receiver Output)
GPIO17  ────→  DI (Driver Input)
GPIO18  ────→  DE/RE (Direction Enable)
5V      ────→  VCC
GND     ────→  GND

RS485 A/B ←──→ Collegamento bus RS485 al Master

DIP Switch (Gate ID: 0-63)
GPIO32 ─┤1├─ Bit 0 (peso 1)
GPIO33 ─┤2├─ Bit 1 (peso 2)
GPIO25 ─┤3├─ Bit 2 (peso 4)
GPIO26 ─┤4├─ Bit 3 (peso 8)
GPIO27 ─┤5├─ Bit 4 (peso 16)
GPIO14 ─┤6├─ Bit 5 (peso 32)
```

### Installazione Firmware

#### 1. Prerequisiti
- Arduino IDE 1.8.x o 2.x
- ESP32 Board Support installato
- Librerie richieste:
  - mbedTLS (incluso in ESP32 core)
  - WiFi (incluso)
  - PubSubClient
  - ArduinoJson

#### 2. Configurazione Arduino IDE
```
Board: "ESP32 Dev Module"
Upload Speed: 115200
CPU Frequency: 240MHz
Flash Frequency: 80MHz
Flash Mode: QIO
Flash Size: 4MB
Partition Scheme: Default
```

#### 3. Caricamento Firmware
1. Apri `RS485_RX.ino` in Arduino IDE
2. Configura la chiave AES (deve corrispondere al master):
   ```cpp
   unsigned char key[33] = "12B791FC264C39CD317BF3C018FCE5B2";
   ```
3. Compila e carica su ESP32
4. Apri Serial Monitor (115200 baud)
5. Verifica MAC address e Gate ID rilevati

#### 4. Configurazione Iniziale
Il master invia automaticamente la configurazione via RS485:
- SSID WiFi
- Password WiFi
- Broker MQTT
- Password QR
- Master ID

### Funzionamento ESP32 Slave

#### Gate ID (DIP Switch)
Il Gate ID identifica univocamente ogni porta (0-63):
- Calcolato automaticamente all'avvio da 6 pin GPIO
- Gate ID = pin32×32 + pin16×16 + pin8×8 + pin4×4 + pin2×2 + pin1×1
- Esempio: DIP [ON,OFF,ON,OFF,OFF,OFF] = 1+4 = Gate ID 5

#### Messaggi Ricevuti dal Master

| Comando | Formato | Azione |
|---------|---------|--------|
| `SS` | SSID WiFi | Salva in EEPROM addr 46 |
| `PA` | Password WiFi | Salva in EEPROM addr 67 |
| `BR` | Broker MQTT | Salva in EEPROM addr 88 |
| `QR` | Password QR | Hash MD5 e salva in EEPROM addr 1 |
| `UP` | Data/Ora sync | Aggiorna RTC interno ESP32 |
| `ENDC` | Fine config + Master ID | Salva Master ID e riavvia |
| `OPEN` | Comando apertura + dati | Valida e apre porta |

#### Comando OPEN - Validazione
Il comando OPEN include:
1. **Timestamp** (8 bytes): anno, mese, giorno, ora, minuto, secondo
   - Tolleranza: ±4 minuti dal timestamp ESP32
2. **Gate Permissions** (9 bytes): bitmap 54 porte
   - Verifica che il Gate ID locale sia autorizzato
   - Se tutti 0 → accesso universale
3. **ID Persona** (3 bytes): identificativo 18 bit (0-262143)

#### Output MQTT
Pubblica eventi su topic `esp32/output` in formato JSON:
```json
{
  "id": "AABBCCDDEEFF_5",
  "access": "2025-10-21T14:30-1234"
}
```

Dove:
- `id`: MAC_GateID del dispositivo slave
- `access`: timestamp ISO + ID persona

#### Apertura Remota MQTT
Sottoscritto a topic `esp32/open`:
- Messaggio atteso: `MASTER_ID_GATE_ID`
- Esempio: `AABBCCDDEEFF_5`
- Se corrisponde → attiva relè per 2.5 secondi

### Troubleshooting ESP32

#### LED e Serial Monitor
```
Boot → Mostra MAC address
     → Mostra Gate ID rilevato
     → Mostra password accesso
     → Tenta connessione WiFi
     → Connessione MQTT broker
```

#### Problemi Comuni

**WiFi non si connette:**
- Verifica configurazione ricevuta dal master
- Controlla EEPROM addr 45,46,66,67 per SSID/Password
- Reset EEPROM: scrivi 255 su addr 45,66,87

**RS485 non riceve:**
- Verifica polarità A/B bus
- Controlla baud rate: deve essere 250000
- Verifica pin DE/RE su GPIO 18
- Test: collega TX a RX per loopback

**Porta non si apre:**
- Verifica timestamp sincronizzato
- Controlla Gate ID DIP switch
- Verifica pin relè GPIO 21
- Controlla validazione gate permissions

**MQTT non pubblica:**
- Verifica broker raggiungibile
- Controlla Master ID salvato in EEPROM
- Topic: `esp32/output` e `esp32/open`

## Changelog

### v2.0.0 - Raspberry Pi Port
- Completa riscrittura in Python
- Ottimizzazioni per Raspberry Pi Zero
- Architettura modulare
- Web server integrato
- Gestione avanzata RTC con DST
- Migliorate performance e affidabilità
- Aggiunto firmware ESP32 slave (RS485_RX.ino)

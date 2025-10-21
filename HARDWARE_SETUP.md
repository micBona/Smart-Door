# Hardware Setup - Guida Dettagliata

Questa guida spiega come collegare correttamente tutto l'hardware al Raspberry Pi Zero.

## Lista Componenti

### Componenti Richiesti

| Componente | Modello/Specifiche | Quantità | Note |
|------------|-------------------|----------|------|
| Raspberry Pi | Zero W o Zero 2 W | 1 | Zero W ha WiFi integrato |
| Camera Module | v1.3, v2 o HQ | 1 | **Connessione CSI** |
| RTC | DS3231 | 1 | Modulo I2C con batteria CR2032 |
| RS485 Converter | MAX485 o simile | 1 | Modulo TTL to RS485 |
| MicroSD Card | 8GB+ Class 10 | 1 | 16GB raccomandati |
| Alimentatore | 5V 2A micro USB | 1 | Ufficiale Raspberry Pi raccomandato |
| Cavo Camera | Flat cable per Pi Zero | 1 | Più corto del cavo standard |

### Componenti Opzionali

- **Case** con supporto camera
- **Header GPIO** 40 pin (se non saldato)
- **Cavi Dupont** femmina-femmina per connessioni
- **Breadboard** per test

## Schema Connessioni

```
┌─────────────────────────────────────────────┐
│         Raspberry Pi Zero W/2W              │
│                                             │
│  CSI Camera     ┌───────────┐              │
│  Connector  ────┤  CAMERA   │              │
│                 └───────────┘              │
│                                             │
│  GPIO Header (40 pin)                       │
│  ┌─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┐ │
│  │ │ │ │ │ │ │ │ │ │ │ │ │ │ │ │ │ │ │ │ │ │
│  └─┴─┴─┴─┴─┴─┴─┴─┴─┴─┴─┴─┴─┴─┴─┴─┴─┴─┴─┴─┘ │
│   1 3 5 7 9 ...                             │
│    2 4 6 8 10...                            │
└─────────────────────────────────────────────┘

Pin 1 (3.3V)  ────────────────> RTC VCC
Pin 2 (5V)    ────────────────> RS485 VCC
Pin 3 (GPIO 2 SDA) ───────────> RTC SDA
Pin 5 (GPIO 3 SCL) ───────────> RTC SCL
Pin 6 (GND)   ────────────────> RTC GND
Pin 7 (GPIO 4) ────────────────> RS485 DE/RE
Pin 8 (GPIO 14 TX) ────────────> RS485 RO
Pin 10 (GPIO 15 RX) ───────────> RS485 DI
Pin 14 (GND)  ────────────────> RS485 GND
```

## 1. Connessione Camera Module (CSI)

### Caratteristiche Connettore CSI

- **Posizione:** Lato opposto ai pin GPIO
- **Tipo:** 15-pin FFC connector
- **Passo:** 1mm
- **Cavo:** Flat Flexible Cable specifico per Pi Zero

### Procedura di Collegamento

#### Passo 1: Identifica il Connettore
```
     ┌──────────────────┐
     │  Raspberry Pi    │
     │                  │
GPIO │                  │ ←── Connettore CSI Camera
     │                  │     (lato opposto GPIO)
     └──────────────────┘
```

#### Passo 2: Apertura Connettore
1. Il connettore ha un **fermo nero** mobile
2. Solleva delicatamente il fermo tirandolo verso l'alto
3. Il fermo si muove di circa 2mm
4. **NON forzare** - deve muoversi facilmente

#### Passo 3: Inserimento Cavo
1. Prendi il cavo flat della camera
2. **Importante:** I contatti argentati devono guardare VERSO la scheda
3. I contatti BLU devono guardare LONTANO dalla scheda
4. Inserisci il cavo completamente nel connettore
5. Verifica che sia dritto e completamente inserito

```
Vista laterale:
                    Fermo
                      ↓
Scheda  ════╣    ║═══════  ← Connettore
              ║  ║
              ║══║  ← Cavo (contatti verso scheda)
                ║
              Camera
```

#### Passo 4: Chiusura
1. Spingi delicatamente il fermo verso il basso
2. Deve bloccarsi con un click
3. Il cavo deve essere ben fermo

#### Passo 5: Verifica Fisica
- [ ] Cavo inserito completamente
- [ ] Contatti verso la scheda
- [ ] Fermo chiuso
- [ ] Cavo non piegato eccessivamente
- [ ] Camera fissata se in case

### Modelli Camera Supportati

| Modello | Risoluzione | MP | Note |
|---------|-------------|----|----- |
| Camera Module v1.3 | 2592x1944 | 5MP | OmniVision OV5647 |
| Camera Module v2 | 3280x2464 | 8MP | Sony IMX219 (raccomandato) |
| HQ Camera | 4056x3040 | 12MP | Sony IMX477 (alta qualità) |
| Camera Module 3 | 4608×2592 | 12MP | Sony IMX708 (ultima versione) |

**Raccomandazione:** Camera Module v2 - ottimo rapporto qualità/prezzo

## 2. Connessione RTC DS3231 (I2C)

### Specifiche Modulo DS3231

- **Tensione:** 3.3V o 5V (usa 3.3V per Pi Zero)
- **Interfaccia:** I2C
- **Indirizzo:** 0x68 (fisso)
- **Pin:** VCC, GND, SDA, SCL

### Schema Connessione

```
DS3231 Module          Raspberry Pi Zero
┌─────────────┐        GPIO Header
│             │
│ VCC    o────┼───────> Pin 1 (3.3V) o Pin 2 (5V)
│ GND    o────┼───────> Pin 6 (GND)
│ SDA    o────┼───────> Pin 3 (GPIO 2 - SDA1)
│ SCL    o────┼───────> Pin 5 (GPIO 3 - SCL1)
│             │
└─────────────┘
```

### Pin Detail

| DS3231 Pin | → | Pi Zero Pin | GPIO | Funzione |
|------------|---|-------------|------|----------|
| VCC | → | Pin 1 | 3.3V | Alimentazione |
| GND | → | Pin 6 | GND | Ground |
| SDA | → | Pin 3 | GPIO 2 | I2C Data |
| SCL | → | Pin 5 | GPIO 3 | I2C Clock |

### Note Importanti

1. **Resistenze Pull-up:** Il modulo DS3231 ha già le resistenze pull-up, non servono esterne
2. **Batteria:** Inserisci una CR2032 nel modulo per mantenere l'ora durante spegnimenti
3. **Tensione:** Preferisci 3.3V (Pin 1) per compatibilità, ma 5V (Pin 2) funziona
4. **Cavi:** Usa cavi corti (<15cm) per ridurre interferenze

### Verifica Connessione

```bash
# Abilita I2C
sudo raspi-config
# Interface Options -> I2C -> Enable

# Riavvia
sudo reboot

# Verifica rilevamento
sudo i2cdetect -y 1

# Output atteso:
#      0  1  2  3  4  5  6  7  8  9  a  b  c  d  e  f
# 00:          -- -- -- -- -- -- -- -- -- -- -- -- --
# 10: -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- --
# 20: -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- --
# 30: -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- --
# 40: -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- --
# 50: -- -- -- -- -- -- -- 57 -- -- -- -- -- -- -- --
# 60: -- -- -- -- -- -- -- -- 68 -- -- -- -- -- -- --
# 70: -- -- -- -- -- -- -- --
#                         ^^ DS3231 rilevato a 0x68
```

## 3. Connessione RS485 Converter

### Specifiche Modulo RS485

- **Chip:** MAX485, MAX3485 o compatibili
- **Tensione:** 5V
- **Velocità:** Fino a 2.5 Mbps (uso: 250000 baud)
- **Pin:** VCC, GND, DI, RO, DE, RE, A, B

### Schema Connessione

```
RS485 Module           Raspberry Pi Zero
┌──────────────┐       GPIO Header
│              │
│ VCC     o────┼──────> Pin 2 (5V)
│ GND     o────┼──────> Pin 14 (GND)
│ DI      o────┼──────> Pin 8 (GPIO 14 - UART TX)
│ RO      o────┼──────> Pin 10 (GPIO 15 - UART RX)
│ DE      o────┼──────┐
│ RE      o────┼──────┤ Collegati insieme
│              │      └> Pin 7 (GPIO 4)
│ A       o────┼──────> RS485 Bus A
│ B       o────┼──────> RS485 Bus B
│              │
└──────────────┘
```

### Pin Detail

| RS485 Pin | → | Pi Zero Pin | GPIO | Funzione |
|-----------|---|-------------|------|----------|
| VCC | → | Pin 2 | 5V | Alimentazione |
| GND | → | Pin 14 | GND | Ground |
| DI (Driver Input) | → | Pin 8 | GPIO 14 (TX) | Dati da Pi a RS485 |
| RO (Receiver Output) | → | Pin 10 | GPIO 15 (RX) | Dati da RS485 a Pi |
| DE (Driver Enable) | → | Pin 7 | GPIO 4 | Controllo TX/RX |
| RE (Receiver Enable) | → | Pin 7 | GPIO 4 | Controllo TX/RX |
| A | → | Bus RS485 | - | Linea differenziale A |
| B | → | Bus RS485 | - | Linea differenziale B |

### Note Importanti

1. **DE e RE collegati insieme:** Controllati dallo stesso pin GPIO 4
   - HIGH = Trasmissione
   - LOW = Ricezione

2. **Terminazione bus:** Se questo è l'ultimo dispositivo sul bus RS485, aggiungi resistenza 120Ω tra A e B

3. **Polarizzazione (opzionale):**
   - Pull-up 560Ω da A a VCC
   - Pull-down 560Ω da B a GND

4. **Cablaggio bus RS485:**
   - Usa cavo twisted pair
   - Massimo 1200m
   - Evita loop di massa

## 4. Schema Pinout Completo Raspberry Pi Zero

```
3.3V     (1) (2)  5V        ← Alimentazione
GPIO2    (3) (4)  5V        ← I2C SDA (RTC)
GPIO3    (5) (6)  GND       ← I2C SCL (RTC)
GPIO4    (7) (8)  GPIO14    ← RS485 DE/RE | UART TX
GND      (9) (10) GPIO15    ← UART RX
GPIO17  (11) (12) GPIO18
GPIO27  (13) (14) GND       ← Ground comune
GPIO22  (15) (16) GPIO23
3.3V    (17) (18) GPIO24
GPIO10  (19) (20) GND
GPIO9   (21) (22) GPIO25
GPIO11  (23) (24) GPIO8
GND     (25) (26) GPIO7
GPIO0   (27) (28) GPIO1
GPIO5   (29) (30) GND
GPIO6   (31) (32) GPIO12
GPIO13  (33) (34) GND
GPIO19  (35) (36) GPIO16
GPIO26  (37) (38) GPIO20
GND     (39) (40) GPIO21
```

## 5. Alimentazione

### Requisiti

- **Tensione:** 5V ± 5%
- **Corrente minima:** 1.2A
- **Corrente raccomandata:** 2A o superiore
- **Connettore:** Micro USB

### Calcolo Consumo

| Componente | Consumo Tipico | Consumo Max |
|------------|----------------|-------------|
| Pi Zero W | 150mA | 300mA |
| Camera Module v2 | 250mA | 300mA |
| RTC DS3231 | 2mA | 5mA |
| RS485 Module | 10mA | 50mA |
| **Totale** | **~410mA** | **~660mA** |

**Raccomandazione:** Alimentatore da 2A per margine di sicurezza

### Alimentatori Consigliati

1. **Alimentatore ufficiale Raspberry Pi** (raccomandato)
2. Alimentatori certificati con protezione cortocircuito
3. **NON usare:** Caricatori telefono economici, power bank scadenti

## 6. Test Hardware

### Checklist Pre-Accensione

Prima di accendere il Raspberry Pi, verifica:

- [ ] Camera Module collegata correttamente (CSI)
- [ ] RTC collegato a pin I2C corretti
- [ ] RS485 collegato a UART e GPIO 4
- [ ] Tutti i GND collegati
- [ ] Nessun corto circuito visibile
- [ ] Alimentatore 5V 2A pronto
- [ ] MicroSD con OS inserita

### Test Componenti Singolarmente

#### 1. Test Base Sistema
```bash
# Primo boot (senza periferiche)
# Verifica che il Pi si accenda e faccia boot

# Controlla temperatura
vcgencmd measure_temp

# Dovrebbe essere < 50°C a riposo
```

#### 2. Test Camera
```bash
# Verifica rilevamento
vcgencmd get_camera
# Expected: supported=1 detected=1

# Test acquisizione
raspistill -o test.jpg -t 2000

# Verifica immagine creata
ls -lh test.jpg
```

#### 3. Test I2C (RTC)
```bash
# Scansione bus I2C
sudo i2cdetect -y 1

# Lettura registro RTC
sudo i2cget -y 1 0x68 0x00

# Dovrebbe restituire un valore hex
```

#### 4. Test UART (RS485)
```bash
# Verifica device
ls -l /dev/serial0

# Test loop interno (scollega RS485 A e B)
# Collega un jumper tra TX e RX per test loopback

# Test trasmissione
echo "TEST" > /dev/serial0

# Se collegato in loopback, dovresti ricevere "TEST"
```

## 7. Troubleshooting Hardware

### Camera non rilevata

**Problema:** `vcgencmd get_camera` mostra `detected=0`

**Soluzioni:**
1. Verifica connessione fisica CSI
2. Ricontrolla orientamento cavo (contatti verso scheda)
3. Prova a ricollegare il cavo
4. Abilita camera: `sudo raspi-config` → Legacy Camera
5. Aggiungi a `/boot/config.txt`:
   ```
   start_x=1
   gpu_mem=128
   ```
6. Prova con un cavo camera diverso (possibile difetto)

### RTC non risponde

**Problema:** `i2cdetect` non mostra 0x68

**Soluzioni:**
1. Verifica cavi SDA/SCL non invertiti
2. Controlla che I2C sia abilitato
3. Prova con cavi più corti
4. Verifica alimentazione RTC (LED acceso?)
5. Testa con multimetro tensione VCC (deve essere 3.3V)

### RS485 non comunica

**Problema:** Nessun dato ricevuto/inviato

**Soluzioni:**
1. Verifica che UART non sia usata per console
2. Controlla `/boot/config.txt`: `enable_uart=1`
3. Verifica pin DE/RE collegato a GPIO 4
4. Controlla polarità A/B sul bus
5. Aggiungi resistenza terminazione se necessario
6. Test loopback: collega TX a RX direttamente

### Alimentazione instabile

**Problema:** Pi si riavvia random, warning "Low voltage"

**Soluzioni:**
1. Usa alimentatore più potente (2.5A)
2. Cavo USB di qualità (corto, spesso)
3. Rimuovi periferiche USB non necessarie
4. Verifica connessioni non ci siano corto circuiti

## 8. Best Practices

### Montaggio

1. **Usa un case** con accesso a GPIO e camera
2. **Fissa i cavi** per evitare disconnessioni
3. **Ventilazione** - assicura flusso d'aria
4. **Protezione ESD** - scarica statica prima di toccare componenti

### Cablaggio

1. Cavi più corti possibile
2. Separa alimentazione da segnali
3. Usa cavi schermati per RS485
4. Evita piegature eccessive cavo camera

### Manutenzione

1. Pulisci polvere periodicamente
2. Verifica connessioni ogni 6 mesi
3. Sostituisci batteria RTC ogni 2-3 anni
4. Controlla temperatura durante uso

---

## Riassunto Collegamenti

| Componente | Connessione | Pin Usati |
|------------|-------------|-----------|
| **Camera Module** | CSI Connector | Connettore dedicato |
| **RTC DS3231** | I2C | Pin 1,3,5,6 (VCC,SDA,SCL,GND) |
| **RS485** | UART + GPIO | Pin 2,7,8,10,14 (VCC,GPIO4,TX,RX,GND) |
| **Alimentazione** | Micro USB | 5V 2A |

**Totale pin GPIO usati: 5 pin** (GPIO 2, 3, 4, 14, 15)
**Pin disponibili: 35 pin** per future espansioni

---

✅ Hardware setup completato! Procedi con l'installazione software.

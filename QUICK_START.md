# Quick Start - QR Master

Guida rapida per avviare il sistema in 5 minuti.

## Prerequisiti

- Raspberry Pi Zero/Zero W/Zero 2 W con Raspberry Pi OS installato
- Connessione SSH attiva
- Hardware collegato (RTC, RS485, Camera)

## Installazione Rapida

### 1. Trasferisci i File

```bash
# Da PC a Raspberry Pi
scp -r Rpi_Master/ pi@raspberrypi.local:/home/pi/qr_master

# Oppure clona da Git
ssh pi@raspberrypi.local
git clone <repository-url> qr_master
```

### 2. Installa

```bash
cd /home/pi/qr_master
chmod +x install.sh
sudo ./install.sh
```

Lo script installerà tutto automaticamente (~5-10 minuti).

### 3. Riavvia

```bash
sudo reboot
```

### 4. Verifica

```bash
# Dopo il riavvio
sudo systemctl status qr-master

# Vedi i log
sudo journalctl -u qr-master -f
```

## Configurazione Base

Modifica `/opt/qr_master/config.json`:

```json
{
    "system": {
        "gate_id": 1
    },
    "security": {
        "qr_password_hash": "TUO_HASH_MD5_QUI"
    }
}
```

Poi riavvia:
```bash
sudo systemctl restart qr-master
```

## Test Hardware

```bash
cd /opt/qr_master
sudo python3 test_components.py
```

## Diagnostica

```bash
cd /opt/qr_master
sudo ./diagnostics.sh
```

## Comandi Essenziali

| Azione | Comando |
|--------|---------|
| Start | `sudo systemctl start qr-master` |
| Stop | `sudo systemctl stop qr-master` |
| Restart | `sudo systemctl restart qr-master` |
| Status | `sudo systemctl status qr-master` |
| Logs | `sudo journalctl -u qr-master -f` |

## Problemi Comuni

### Servizio non parte

```bash
# Vedi errori
sudo journalctl -u qr-master -n 50

# Test manuale
cd /opt/qr_master
sudo python3 qr_master.py
```

### Camera non funziona

```bash
# Abilita camera
sudo raspi-config
# Interface Options -> Legacy Camera -> Enable

# Verifica rilevamento
vcgencmd get_camera
# Deve mostrare: supported=1 detected=1

# Test acquisizione
raspistill -o test.jpg -t 2000

# Se non funziona, verifica connessione fisica CSI
# Il cavo deve avere i contatti verso la scheda
```

### RTC non rilevato

```bash
# Abilita I2C
sudo raspi-config
# Interface Options -> I2C -> Enable

# Verifica
sudo i2cdetect -y 1
```

### RS485 non comunica

```bash
# Abilita UART
sudo raspi-config
# Interface Options -> Serial Port
# Login shell -> No
# Serial port -> Yes

# Riavvia
sudo reboot
```

## Prossimi Passi

Leggi la documentazione completa:
- `README.md` - Documentazione dettagliata
- `MIGRATION_GUIDE.md` - Se migri da ESP32
- `OTTIMIZZAZIONI.md` - Dettagli tecnici

## Supporto

Per problemi:
1. Esegui `./diagnostics.sh`
2. Controlla i log con `journalctl`
3. Consulta README.md

---

**Tutto pronto! Il sistema dovrebbe essere operativo. 🎉**

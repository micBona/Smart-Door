#!/bin/bash
# Script di diagnostica rapida per QR Master
# Uso: sudo ./diagnostics.sh

echo "╔════════════════════════════════════════════════════════════╗"
echo "║                                                            ║"
echo "║          QR Master - Diagnostica Sistema                  ║"
echo "║                                                            ║"
echo "╚════════════════════════════════════════════════════════════╝"
echo ""

# Colori
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Funzione per check con colore
check_status() {
    if [ $1 -eq 0 ]; then
        echo -e "${GREEN}✓${NC} $2"
        return 0
    else
        echo -e "${RED}✗${NC} $2"
        return 1
    fi
}

# 1. Sistema
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "1. INFORMAZIONI SISTEMA"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"

# Modello Raspberry Pi
if [ -f /proc/device-tree/model ]; then
    MODEL=$(cat /proc/device-tree/model)
    echo "Modello: $MODEL"
else
    echo "Modello: Non rilevato"
fi

# OS Version
if [ -f /etc/os-release ]; then
    . /etc/os-release
    echo "OS: $PRETTY_NAME"
fi

# Kernel
echo "Kernel: $(uname -r)"

# Uptime
echo "Uptime: $(uptime -p)"

# Temperature
if [ -f /sys/class/thermal/thermal_zone0/temp ]; then
    TEMP=$(cat /sys/class/thermal/thermal_zone0/temp)
    TEMP_C=$((TEMP/1000))
    if [ $TEMP_C -gt 70 ]; then
        echo -e "Temperatura: ${RED}${TEMP_C}°C (ALTA!)${NC}"
    elif [ $TEMP_C -gt 60 ]; then
        echo -e "Temperatura: ${YELLOW}${TEMP_C}°C${NC}"
    else
        echo -e "Temperatura: ${GREEN}${TEMP_C}°C${NC}"
    fi
fi

# RAM
FREE_MEM=$(free -m | awk 'NR==2{printf "%.0f/%.0f MB (%.0f%%)", $3,$2,$3*100/$2 }')
echo "RAM: $FREE_MEM"

# Disk
DISK_USAGE=$(df -h / | awk 'NR==2{print $3"/"$2" ("$5")"}')
echo "Disk: $DISK_USAGE"

echo ""

# 2. Servizio QR Master
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "2. SERVIZIO QR-MASTER"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"

# Service status
systemctl is-active --quiet qr-master
check_status $? "Servizio attivo"

systemctl is-enabled --quiet qr-master
check_status $? "Servizio abilitato all'avvio"

# Service info
if systemctl is-active --quiet qr-master; then
    PID=$(systemctl show -p MainPID --value qr-master)
    if [ "$PID" != "0" ]; then
        echo "PID: $PID"
        CPU=$(ps -p $PID -o %cpu --no-headers)
        MEM=$(ps -p $PID -o %mem --no-headers)
        echo "CPU: ${CPU}%"
        echo "MEM: ${MEM}%"
    fi
fi

# File applicazione
if [ -f /opt/qr_master/qr_master.py ]; then
    check_status 0 "File applicazione presente"
else
    check_status 1 "File applicazione NON trovato"
fi

# Config file
if [ -f /opt/qr_master/config.json ]; then
    check_status 0 "File configurazione presente"
    # Valida JSON
    if python3 -m json.tool /opt/qr_master/config.json > /dev/null 2>&1; then
        check_status 0 "Configurazione JSON valida"
    else
        check_status 1 "Configurazione JSON INVALIDA"
    fi
else
    check_status 1 "File configurazione NON trovato"
fi

echo ""

# 3. Hardware I2C
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "3. HARDWARE - I2C (RTC)"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"

# I2C abilitato
if [ -c /dev/i2c-1 ]; then
    check_status 0 "I2C abilitato (/dev/i2c-1)"

    # Detect DS3231
    if command -v i2cdetect &> /dev/null; then
        I2C_DEVICES=$(i2cdetect -y 1 2>/dev/null | grep -E ' 68 ' | wc -l)
        if [ $I2C_DEVICES -gt 0 ]; then
            check_status 0 "RTC DS3231 rilevato (0x68)"
        else
            check_status 1 "RTC DS3231 NON rilevato"
            echo "  Esegui: sudo i2cdetect -y 1"
        fi
    else
        echo -e "${YELLOW}⚠${NC} i2cdetect non disponibile"
    fi
else
    check_status 1 "I2C NON abilitato"
    echo "  Abilita con: sudo raspi-config -> Interface Options -> I2C"
fi

echo ""

# 4. Hardware UART
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "4. HARDWARE - UART (RS485)"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"

# UART presente
if [ -c /dev/serial0 ]; then
    check_status 0 "UART disponibile (/dev/serial0)"

    # Link simbolico
    UART_LINK=$(readlink -f /dev/serial0)
    echo "  Link: $UART_LINK"

    # Permessi
    if groups | grep -q dialout; then
        check_status 0 "Utente nel gruppo dialout"
    else
        check_status 1 "Utente NON nel gruppo dialout"
        echo "  Esegui: sudo usermod -a -G dialout $USER"
    fi
else
    check_status 1 "UART NON disponibile"
    echo "  Verifica /boot/config.txt: enable_uart=1"
fi

# Config UART in config.txt
if grep -q "^enable_uart=1" /boot/config.txt 2>/dev/null; then
    check_status 0 "UART abilitata in config.txt"
else
    check_status 1 "UART NON abilitata in config.txt"
fi

echo ""

# 5. Camera Module (CSI)
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "5. HARDWARE - CAMERA MODULE (CSI)"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"

# Camera rilevata
if command -v vcgencmd &> /dev/null; then
    CAMERA_STATUS=$(vcgencmd get_camera 2>/dev/null)
    if echo "$CAMERA_STATUS" | grep -q "detected=1"; then
        check_status 0 "Camera Module rilevata (CSI)"
        echo "  $CAMERA_STATUS"
    else
        check_status 1 "Camera Module NON rilevata"
        echo "  Verifica:"
        echo "  - Cavo flat CSI collegato correttamente"
        echo "  - Contatti verso la scheda"
        echo "  - Fermo connettore chiuso"
    fi
fi

# Video devices
VIDEO_DEVICES=$(ls /dev/video* 2>/dev/null | wc -l)
if [ $VIDEO_DEVICES -gt 0 ]; then
    check_status 0 "Device video disponibili: $VIDEO_DEVICES"
    ls -l /dev/video* 2>/dev/null | awk '{print "  "$NF}'
else
    check_status 1 "Nessun device video trovato"
    echo "  Abilita con: sudo raspi-config -> Legacy Camera"
fi

# Permessi video
if groups | grep -q video; then
    check_status 0 "Utente nel gruppo video"
else
    check_status 1 "Utente NON nel gruppo video"
    echo "  Esegui: sudo usermod -a -G video $USER"
fi

echo ""

# 6. Dipendenze Python
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "6. DIPENDENZE PYTHON"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"

PACKAGES=("pycryptodome" "cv2" "pyzbar" "serial" "smbus2" "flask" "PIL" "numpy")
PACKAGE_NAMES=("pycryptodome" "opencv-python" "pyzbar" "pyserial" "smbus2" "flask" "Pillow" "numpy")

for i in "${!PACKAGES[@]}"; do
    if python3 -c "import ${PACKAGES[$i]}" 2>/dev/null; then
        check_status 0 "${PACKAGE_NAMES[$i]}"
    else
        check_status 1 "${PACKAGE_NAMES[$i]} NON installato"
    fi
done

echo ""

# 7. Network
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "7. NETWORK"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"

# IP Address
IP_ETH0=$(ip -4 addr show eth0 2>/dev/null | grep -oP '(?<=inet\s)\d+(\.\d+){3}' | head -1)
IP_WLAN0=$(ip -4 addr show wlan0 2>/dev/null | grep -oP '(?<=inet\s)\d+(\.\d+){3}' | head -1)

if [ -n "$IP_ETH0" ]; then
    echo -e "${GREEN}✓${NC} Ethernet: $IP_ETH0"
fi

if [ -n "$IP_WLAN0" ]; then
    echo -e "${GREEN}✓${NC} WiFi: $IP_WLAN0"
fi

if [ -z "$IP_ETH0" ] && [ -z "$IP_WLAN0" ]; then
    echo -e "${RED}✗${NC} Nessuna connessione di rete"
fi

# Gateway
GATEWAY=$(ip route | grep default | awk '{print $3}' | head -1)
if [ -n "$GATEWAY" ]; then
    echo "Gateway: $GATEWAY"

    # Ping gateway
    if ping -c 1 -W 2 $GATEWAY &>/dev/null; then
        check_status 0 "Gateway raggiungibile"
    else
        check_status 1 "Gateway NON raggiungibile"
    fi
fi

# Internet connectivity
if ping -c 1 -W 3 8.8.8.8 &>/dev/null; then
    check_status 0 "Connessione internet"
else
    check_status 1 "Nessuna connessione internet"
fi

echo ""

# 8. Logs
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "8. ULTIMI LOG SERVIZIO"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"

if systemctl is-active --quiet qr-master; then
    echo "Ultimi 10 log:"
    journalctl -u qr-master -n 10 --no-pager | tail -n +2
else
    echo -e "${YELLOW}Servizio non attivo, nessun log recente${NC}"
fi

echo ""

# 9. Raccomandazioni
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "9. RACCOMANDAZIONI"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"

ISSUES=0

# Check temperature
if [ -f /sys/class/thermal/thermal_zone0/temp ]; then
    TEMP=$(cat /sys/class/thermal/thermal_zone0/temp)
    TEMP_C=$((TEMP/1000))
    if [ $TEMP_C -gt 70 ]; then
        echo -e "${RED}⚠${NC} Temperatura alta! Verifica raffreddamento"
        ISSUES=$((ISSUES+1))
    fi
fi

# Check disk space
DISK_PERCENT=$(df / | awk 'NR==2{print $5}' | sed 's/%//')
if [ $DISK_PERCENT -gt 80 ]; then
    echo -e "${YELLOW}⚠${NC} Spazio disco basso ($DISK_PERCENT%)"
    ISSUES=$((ISSUES+1))
fi

# Check service
if ! systemctl is-active --quiet qr-master; then
    echo -e "${RED}⚠${NC} Servizio qr-master non attivo"
    echo "  Avvia con: sudo systemctl start qr-master"
    ISSUES=$((ISSUES+1))
fi

# Check I2C
if [ ! -c /dev/i2c-1 ]; then
    echo -e "${YELLOW}⚠${NC} I2C non abilitato"
    echo "  Abilita con: sudo raspi-config"
    ISSUES=$((ISSUES+1))
fi

# Check UART
if [ ! -c /dev/serial0 ]; then
    echo -e "${YELLOW}⚠${NC} UART non disponibile"
    echo "  Verifica /boot/config.txt"
    ISSUES=$((ISSUES+1))
fi

if [ $ISSUES -eq 0 ]; then
    echo -e "${GREEN}✓${NC} Nessun problema rilevato!"
else
    echo ""
    echo -e "${YELLOW}Trovati $ISSUES problemi da risolvere${NC}"
fi

echo ""
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "Diagnostica completata"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo ""
echo "Comandi utili:"
echo "  Status:  sudo systemctl status qr-master"
echo "  Logs:    sudo journalctl -u qr-master -f"
echo "  Test:    cd /opt/qr_master && sudo python3 test_components.py"
echo "  Restart: sudo systemctl restart qr-master"
echo ""

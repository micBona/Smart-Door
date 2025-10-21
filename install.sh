#!/bin/bash
# Script di installazione per QR Master su Raspberry Pi Zero

echo "=========================================="
echo "QR Master - Script di Installazione"
echo "=========================================="

# Verifica se eseguito come root
if [ "$EUID" -ne 0 ]; then
  echo "Errore: esegui questo script come root (sudo ./install.sh)"
  exit 1
fi

echo "1. Aggiornamento sistema..."
apt-get update
apt-get upgrade -y

echo "2. Installazione dipendenze sistema..."
apt-get install -y \
  python3 \
  python3-pip \
  python3-dev \
  python3-smbus \
  i2c-tools \
  libopencv-dev \
  python3-opencv \
  libzbar0 \
  git \
  vim

echo "3. Abilitazione I2C per RTC DS3231..."
raspi-config nonint do_i2c 0

echo "4. Abilitazione Camera Module (CSI)..."
raspi-config nonint do_camera 0
# Aggiungi configurazione camera a config.txt
if ! grep -q "start_x=1" /boot/config.txt; then
  echo "start_x=1" >> /boot/config.txt
fi

echo "5. Configurazione UART per RS485..."
raspi-config nonint do_serial 1  # Disabilita login shell
raspi-config nonint set_config_var enable_uart 1 /boot/config.txt

echo "6. Installazione dipendenze Python..."
pip3 install --upgrade pip
pip3 install -r requirements.txt

echo "7. Configurazione permessi utente..."
echo "   - Aggiunta utente 'pi' ai gruppi: gpio, dialout, i2c, video"
usermod -a -G gpio,dialout,i2c,video pi

echo "8. Creazione directory di lavoro..."
INSTALL_DIR="/opt/qr_master"
mkdir -p $INSTALL_DIR
echo "   - Copia file applicazione in $INSTALL_DIR"
cp *.py $INSTALL_DIR/
cp config.json $INSTALL_DIR/
chmod +x $INSTALL_DIR/qr_master.py
chmod +x $INSTALL_DIR/test_components.py

echo "9. Creazione servizio systemd..."
cat > /etc/systemd/system/qr-master.service << 'EOF'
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
EOF

echo "10. Abilitazione servizio systemd..."
systemctl daemon-reload
systemctl enable qr-master.service
echo "   - Servizio qr-master configurato per avvio automatico"

echo "11. Ottimizzazioni per Raspberry Pi Zero..."
# Aumenta memoria GPU per Camera Module
if ! grep -q "gpu_mem=128" /boot/config.txt; then
  echo "gpu_mem=128" >> /boot/config.txt
  echo "   - Memoria GPU aumentata a 128MB per Camera Module"
fi

# Ottimizzazione CPU (overclock leggero)
if ! grep -q "arm_freq=1000" /boot/config.txt; then
  echo "arm_freq=1000" >> /boot/config.txt
  echo "   - CPU overclock a 1GHz (sicuro per Pi Zero)"
fi

# Ottimizzazione I2C speed
if ! grep -q "dtparam=i2c_arm_baudrate" /boot/config.txt; then
  echo "dtparam=i2c_arm_baudrate=400000" >> /boot/config.txt
  echo "   - I2C speed aumentata a 400kHz"
fi

echo ""
echo "=========================================="
echo "✓ Installazione completata con successo!"
echo "=========================================="
echo ""
echo "Riepilogo installazione:"
echo "  ✓ Dipendenze sistema installate"
echo "  ✓ Dipendenze Python installate"
echo "  ✓ I2C abilitato (RTC DS3231)"
echo "  ✓ Camera Module CSI abilitata"
echo "  ✓ UART abilitata (RS485)"
echo "  ✓ Permessi utente configurati"
echo "  ✓ File copiati in /opt/qr_master"
echo "  ✓ Servizio systemd creato e abilitato"
echo "  ✓ Ottimizzazioni applicate"
echo ""
echo "=========================================="
echo "PROSSIMI PASSI:"
echo "=========================================="
echo ""
echo "1. RIAVVIA il sistema:"
echo "   sudo reboot"
echo ""
echo "2. Dopo il riavvio, verifica lo stato:"
echo "   sudo systemctl status qr-master"
echo ""
echo "3. Visualizza i log in tempo reale:"
echo "   sudo journalctl -u qr-master -f"
echo ""
echo "4. Esegui test hardware (opzionale):"
echo "   cd /opt/qr_master"
echo "   sudo python3 test_components.py"
echo ""
echo "5. Esegui diagnostica completa (opzionale):"
echo "   cd /opt/qr_master"
echo "   sudo ./diagnostics.sh"
echo ""
echo "=========================================="
echo "CONFIGURAZIONE:"
echo "=========================================="
echo ""
echo "Modifica la configurazione del sistema:"
echo "   sudo nano /opt/qr_master/config.json"
echo ""
echo "Dopo modifiche, riavvia il servizio:"
echo "   sudo systemctl restart qr-master"
echo ""
echo "=========================================="
echo "HARDWARE VERIFICATO?"
echo "=========================================="
echo ""
echo "Assicurati che sia collegato:"
echo "  - Camera Module v2 al connettore CSI"
echo "  - RTC DS3231 ai pin I2C (SDA/SCL)"
echo "  - RS485 Converter all'UART"
echo ""
echo "Consulta HARDWARE_SETUP.md per dettagli"
echo ""

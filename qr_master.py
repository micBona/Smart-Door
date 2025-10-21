#!/usr/bin/env python3
"""
QR Code Master - Raspberry Pi Version
Sistema di controllo accessi basato su QR code
Porta da ESP32 a Raspberry Pi Zero con ottimizzazioni
"""

import time
import threading
import signal
import sys
from datetime import datetime

from config_manager import ConfigManager
from crypto_manager import CryptoManager
from rtc_manager import RTCManager
from rs485_manager import RS485Manager
from qr_scanner import QRScanner
from qr_validator import QRValidator
from web_server import WebConfigServer


class QRMasterSystem:
    """Sistema principale di gestione QR code"""

    def __init__(self):
        """Inizializza il sistema"""
        print("=" * 60)
        print("QR Code Master - Raspberry Pi Zero Edition")
        print("=" * 60)

        # Carica configurazione
        self.config = ConfigManager()
        self.running = False
        self.already_opened = False
        self.already_opened_counter = 0
        self.resource_busy = False

        # Inizializza componenti
        self._init_components()

        # Setup signal handler per shutdown pulito
        signal.signal(signal.SIGINT, self._signal_handler)
        signal.signal(signal.SIGTERM, self._signal_handler)

    def _init_components(self):
        """Inizializza tutti i componenti del sistema"""

        # Crypto manager
        key = self.config.get('security.aes_key')
        iv = self.config.get('security.aes_iv')
        self.crypto = CryptoManager(key, iv)

        # Aggiorna chiave se password QR è configurata
        qr_pwd_hash = self.config.get('security.qr_password_hash')
        if qr_pwd_hash:
            self.crypto.update_key(qr_pwd_hash)

        # RTC manager
        rtc_bus = self.config.get('hardware.i2c_bus', 1)
        self.rtc = RTCManager(rtc_bus)

        # RS485 manager
        rs485_pin = self.config.get('hardware.rs485_enable_pin', 4)
        self.rs485 = RS485Manager(enable_pin=rs485_pin)

        # QR Scanner
        camera_id = self.config.get('hardware.camera_device', 0)
        self.scanner = QRScanner(camera_id, resolution=(640, 480))

        # QR Validator
        tolerance = self.config.get('timing.access_tolerance_minutes', 15)
        self.validator = QRValidator(tolerance)

        # Web server (solo in modalità configurazione)
        boot_mode = self.config.get('system.boot_mode', 0)
        self.web_server = None

        if boot_mode == 1:
            web_port = self.config.get('network.web_port', 80)
            self.web_server = WebConfigServer(web_port, self._handle_web_config)

        print("Componenti inizializzati correttamente")

    def _signal_handler(self, signum, frame):
        """Handler per segnali di terminazione"""
        print("\nRicevuto segnale di terminazione...")
        self.stop()
        sys.exit(0)

    def _handle_web_config(self, config_data: dict):
        """
        Gestisce configurazione ricevuta dal web server

        Args:
            config_data: Dati di configurazione
        """
        print("Ricevuta nuova configurazione via web")

        # Invia configurazione agli slave via RS485
        if config_data['ssid']:
            self._send_config_to_slaves('SS', config_data['ssid'])

        if config_data['password']:
            self._send_config_to_slaves('PA', config_data['password'])

        if config_data['broker']:
            self._send_config_to_slaves('BR', config_data['broker'])

        # Aggiorna RTC se richiesto
        if config_data['datetime']:
            self._update_rtc_from_string(config_data['datetime'])

        # Salva numero porte
        if config_data['gates']:
            try:
                gates = int(config_data['gates'])
                self.config.set('system.gate_id', gates)
            except ValueError:
                pass

        # Aggiorna password QR
        if config_data['qr_password']:
            pwd_hash = self.crypto.md5_hash(config_data['qr_password'])
            self.config.set('security.qr_password_hash', pwd_hash)
            self.crypto.update_key(pwd_hash)

            # Invia agli slave
            self._send_config_to_slaves('QR', config_data['qr_password'])

        # Invia comando ENDC (end configuration)
        mac = self.config.get_mac_address()
        end_cmd = f"ENDC{mac}"
        encrypted = self.crypto.encrypt_to_hex(end_cmd)
        self.rs485.transmit(encrypted, delay_ms=50)

        # Salva configurazione
        self.config.save()

        # Programma riavvio in modalità normale
        print("Configurazione completata, riavvio in modalità normale...")
        time.sleep(3)
        self.config.set('system.boot_mode', 0)
        # In un sistema reale qui si farebbe: os.system('sudo reboot')

    def _send_config_to_slaves(self, prefix: str, data: str):
        """
        Invia configurazione agli slave via RS485

        Args:
            prefix: Prefisso comando (SS, PA, BR, QR)
            data: Dati da inviare
        """
        try:
            if prefix in ['SS', 'PA', 'BR']:
                # Formato: PREFIX + LENGTH + DATA
                message = f"{prefix}{chr(len(data) + 33)}{data}"
            else:
                # QR password: solo PREFIX + DATA
                message = f"{prefix}{data}"

            encrypted = self.crypto.encrypt_to_hex(message)
            self.rs485.transmit(encrypted, delay_ms=50)
            time.sleep(3)

            print(f"Configurazione {prefix} inviata agli slave")
        except Exception as e:
            print(f"Errore invio configurazione: {e}")

    def _update_rtc_from_string(self, datetime_str: str):
        """
        Aggiorna RTC da stringa datetime-local

        Args:
            datetime_str: Stringa formato "YYYY-MM-DDTHH:MM"
        """
        try:
            dt = datetime.strptime(datetime_str, '%Y-%m-%dT%H:%M')

            # Aggiusta per DST se necessario
            if self.rtc.detect_dst(dt):
                from datetime import timedelta
                dt = dt + timedelta(hours=1)

            self.rtc.write_datetime(dt)
            print(f"RTC aggiornato: {dt}")
        except Exception as e:
            print(f"Errore aggiornamento RTC: {e}")

    def _sync_time_to_slaves(self):
        """Sincronizza data/ora con gli slave via RS485"""
        try:
            dt, weekday, is_dst, year_offset = self.rtc.get_adjusted_datetime()

            year_h = dt.year // 100
            year_l = dt.year % 100

            # Formato messaggio: UP + year_h + year_l + year_offset + month + day + wday + hour + minute + second
            message = (
                f"UP"
                f"{chr(year_h + 33)}"
                f"{chr(year_l + 33)}"
                f"{chr(year_offset + 33)}"
                f"-{chr(dt.month + 33)}"
                f"-{chr(dt.day + 33)}"
                f"{chr(weekday + 33)}"
                f"{chr(dt.hour + 33)}"
                f":{chr(dt.minute + 33)}"
                f"{chr(dt.second + 33)}"
            )

            encrypted = self.crypto.encrypt_to_hex(message)
            self.rs485.transmit(encrypted, delay_ms=50)

            print(f"Time sync inviato: {dt.strftime('%Y-%m-%d %H:%M:%S')}")
        except Exception as e:
            print(f"Errore sync tempo: {e}")

    def _process_qr_code(self, qr_data_encrypted: str):
        """
        Processa un QR code

        Args:
            qr_data_encrypted: Dati QR criptati in hex
        """
        if self.already_opened:
            return

        # Decripta
        decrypted = self.crypto.decrypt(qr_data_encrypted)

        if not decrypted:
            print("Errore decrittografia QR")
            return

        # Parse QR
        qr_parsed = self.validator.parse_qr_token(decrypted)

        if not qr_parsed:
            print("QR code invalido")
            return

        # Gestisci configurazione
        if qr_parsed['msg_id'] == 'CO':
            print("Modalità configurazione rilevata")
            config_token = qr_parsed.get('config_token')

            if config_token and len(config_token) == 16:
                # Salva SSID e password WiFi
                self.config.set('network.wifi_ssid', config_token[:8], save=False)
                self.config.set('network.wifi_password', config_token[8:16], save=False)
                self.config.set('system.boot_mode', 1)
                self.config.save()

                # Invia segnale toggle
                self.rs485.send_toggle_signal(count=3)

                print("Configurazione salvata, riavvio in modalità setup...")
                time.sleep(1)
                # os.system('sudo reboot')
            return

        # Gestisci accesso normale (P1)
        if qr_parsed['msg_id'] == 'P1':
            dt, weekday, is_dst, year_offset = self.rtc.get_adjusted_datetime()

            # Valida accesso
            access_granted, access_info = self.validator.validate_qr_access(qr_parsed, dt)

            if access_granted and access_info:
                print(f"ACCESSO CONCESSO - ID: {access_info['identifier']}")

                self.resource_busy = True
                self._send_open_command(access_info, dt, year_offset)
                self.already_opened = True
                self.resource_busy = False
            else:
                print("ACCESSO NEGATO")

    def _send_open_command(self, access_info: dict, dt: datetime, year_offset: int):
        """
        Invia comando di apertura allo slave

        Args:
            access_info: Informazioni accesso
            dt: datetime corrente
            year_offset: offset anno
        """
        try:
            year_h = dt.year // 100
            year_l = dt.year % 100

            # Ricostruisci ID persona da identifier
            identifier = access_info['identifier']
            id_p0 = (identifier >> 12) & 0x3F
            id_p1 = (identifier >> 6) & 0x3F
            id_p2 = identifier & 0x3F

            # Formato comando apertura
            message = (
                f"{chr(year_h + 33)}"
                f"{chr(year_l + 33)}"
                f"{chr(year_offset + 33)}"
                f"{chr(dt.month + 33)}"
                f"{chr(dt.day + 33)}"
                f"{chr(dt.hour + 33)}"
                f"{chr(dt.minute + 33)}"
                f"{chr(dt.second + 33)}"
                f"{access_info['gate_data']}"  # 9 caratteri
                f"{chr(id_p0 + 33)}"
                f"{chr(id_p1 + 33)}"
                f"{chr(id_p2 + 33)}"
                f"OPEN"
            )

            encrypted = self.crypto.encrypt_to_hex(message)
            self.rs485.transmit(encrypted, delay_ms=100)

            print(f"Comando apertura inviato: {dt.strftime('%Y-%m-%d %H:%M:%S')}")

        except Exception as e:
            print(f"Errore invio comando apertura: {e}")

    def _qr_scan_loop(self):
        """Loop principale di scansione QR"""
        scan_delay = self.config.get('timing.qr_scan_delay', 50) / 1000.0

        while self.running:
            try:
                qr_code = self.scanner.get_qr_code(timeout=0.1)

                if qr_code:
                    print(f"QR code rilevato")
                    self._process_qr_code(qr_code['data'])

                # Gestione already_opened
                if self.already_opened:
                    self.already_opened_counter += 1
                    if self.already_opened_counter >= 3:
                        self.already_opened = False
                        self.already_opened_counter = 0

                time.sleep(scan_delay)

            except Exception as e:
                print(f"Errore loop scansione: {e}")
                time.sleep(1)

    def _time_sync_loop(self):
        """Loop di sincronizzazione tempo"""
        sync_interval = self.config.get('timing.time_sync_interval', 900000) / 1000.0

        time.sleep(10)  # Delay iniziale

        while self.running:
            try:
                if not self.resource_busy:
                    self._sync_time_to_slaves()
                    time.sleep(sync_interval)
                else:
                    time.sleep(60)  # Riprova dopo 1 minuto se occupato

            except Exception as e:
                print(f"Errore loop sync tempo: {e}")
                time.sleep(60)

    def start(self):
        """Avvia il sistema"""
        boot_mode = self.config.get('system.boot_mode', 0)

        if boot_mode == 1:
            # Modalità configurazione
            print("\n*** MODALITÀ CONFIGURAZIONE ***")
            print("Avvio web server per configurazione...")

            if self.web_server:
                self.web_server.start()
                print(f"Accedi all'interfaccia web per configurare il sistema")
                print("(Il sistema rimarrà in attesa)")

                # Resta in attesa
                try:
                    while True:
                        time.sleep(1)
                except KeyboardInterrupt:
                    pass

        else:
            # Modalità normale
            print("\n*** MODALITÀ NORMALE ***")
            print("Avvio scansione QR code...")

            self.running = True

            # Avvia scanner
            self.scanner.start_scanning()

            # Avvia thread di scansione
            scan_thread = threading.Thread(target=self._qr_scan_loop, daemon=True)
            scan_thread.start()

            # Avvia thread di sincronizzazione tempo
            sync_thread = threading.Thread(target=self._time_sync_loop, daemon=True)
            sync_thread.start()

            print("Sistema avviato e operativo")
            print("Premi Ctrl+C per terminare")

            # Main loop
            try:
                while self.running:
                    time.sleep(1)
            except KeyboardInterrupt:
                pass

    def stop(self):
        """Ferma il sistema"""
        print("\nArresto sistema...")
        self.running = False

        if self.scanner:
            self.scanner.release()

        if self.rs485:
            self.rs485.close()

        if self.web_server:
            self.web_server.stop()

        print("Sistema arrestato")


def main():
    """Entry point principale"""
    system = QRMasterSystem()
    system.start()


if __name__ == '__main__':
    main()

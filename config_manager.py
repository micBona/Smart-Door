"""
Gestore configurazione e persistenza dati
"""

import json
import os
from typing import Any, Optional


class ConfigManager:
    """Gestisce la configurazione del sistema e la persistenza"""

    DEFAULT_CONFIG = {
        "system": {
            "gate_id": 0,
            "boot_mode": 0,
            "mac_address": ""
        },
        "network": {
            "wifi_ssid": "",
            "wifi_password": "",
            "mqtt_broker": "",
            "web_port": 80
        },
        "security": {
            "aes_key": "12B791FC264C39CD317BF3C018FCE5B2",
            "aes_iv": "qwertzuiopasdfgh",
            "qr_password_hash": ""
        },
        "hardware": {
            "rs485_enable_pin": 4,
            "camera_device": 0,
            "i2c_bus": 1,
            "rtc_address": "0x68"
        },
        "timing": {
            "qr_scan_delay": 50,
            "time_sync_interval": 900000,
            "access_tolerance_minutes": 15
        }
    }

    def __init__(self, config_file: str = 'config.json'):
        """
        Inizializza il gestore configurazione

        Args:
            config_file: Path al file di configurazione
        """
        self.config_file = config_file
        self.config = self.DEFAULT_CONFIG.copy()
        self.load()

    def load(self) -> bool:
        """
        Carica la configurazione dal file

        Returns:
            bool: True se caricamento riuscito
        """
        try:
            if os.path.exists(self.config_file):
                with open(self.config_file, 'r') as f:
                    loaded_config = json.load(f)
                    # Merge con default per gestire nuove chiavi
                    self._merge_config(self.config, loaded_config)
                print(f"Configurazione caricata da {self.config_file}")
                return True
            else:
                print(f"File configurazione non trovato, usando default")
                self.save()
                return False
        except Exception as e:
            print(f"Errore caricamento configurazione: {e}")
            return False

    def save(self) -> bool:
        """
        Salva la configurazione su file

        Returns:
            bool: True se salvataggio riuscito
        """
        try:
            with open(self.config_file, 'w') as f:
                json.dump(self.config, f, indent=4)
            print(f"Configurazione salvata in {self.config_file}")
            return True
        except Exception as e:
            print(f"Errore salvataggio configurazione: {e}")
            return False

    def _merge_config(self, base: dict, update: dict):
        """Merge ricorsivo di configurazioni"""
        for key, value in update.items():
            if key in base and isinstance(base[key], dict) and isinstance(value, dict):
                self._merge_config(base[key], value)
            else:
                base[key] = value

    def get(self, path: str, default: Any = None) -> Any:
        """
        Ottiene un valore dalla configurazione

        Args:
            path: Path in formato "section.key" (es. "system.gate_id")
            default: Valore default se non trovato

        Returns:
            Valore configurato o default
        """
        try:
            parts = path.split('.')
            value = self.config

            for part in parts:
                value = value[part]

            return value
        except (KeyError, TypeError):
            return default

    def set(self, path: str, value: Any, save: bool = True):
        """
        Imposta un valore nella configurazione

        Args:
            path: Path in formato "section.key"
            value: Valore da impostare
            save: Se True salva immediatamente su file
        """
        try:
            parts = path.split('.')
            config_ref = self.config

            # Naviga fino al penultimo elemento
            for part in parts[:-1]:
                if part not in config_ref:
                    config_ref[part] = {}
                config_ref = config_ref[part]

            # Imposta il valore
            config_ref[parts[-1]] = value

            if save:
                self.save()

        except Exception as e:
            print(f"Errore impostazione configurazione: {e}")

    def get_section(self, section: str) -> dict:
        """
        Ottiene un'intera sezione della configurazione

        Args:
            section: Nome sezione

        Returns:
            dict: Sezione o dict vuoto
        """
        return self.config.get(section, {})

    def update_section(self, section: str, data: dict, save: bool = True):
        """
        Aggiorna un'intera sezione

        Args:
            section: Nome sezione
            data: Nuovi dati
            save: Se True salva immediatamente
        """
        if section in self.config:
            self.config[section].update(data)
            if save:
                self.save()

    def get_mac_address(self) -> str:
        """
        Ottiene il MAC address del sistema

        Returns:
            str: MAC address o stringa vuota
        """
        try:
            # Prova a leggere da file di sistema
            with open('/sys/class/net/eth0/address', 'r') as f:
                mac = f.read().strip().replace(':', '').upper()
                self.set('system.mac_address', mac)
                return mac
        except:
            try:
                # Fallback su wlan0
                with open('/sys/class/net/wlan0/address', 'r') as f:
                    mac = f.read().strip().replace(':', '').upper()
                    self.set('system.mac_address', mac)
                    return mac
            except:
                # Usa quello salvato o vuoto
                return self.get('system.mac_address', '')

    def reset_to_defaults(self):
        """Resetta la configurazione ai valori di default"""
        self.config = self.DEFAULT_CONFIG.copy()
        self.save()
        print("Configurazione resettata ai valori di default")

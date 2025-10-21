"""
Modulo per la gestione dell'RTC DS3231
Gestisce sincronizzazione oraria e rilevamento ora legale/solare
"""

from datetime import datetime, timedelta
from typing import Tuple
import time

try:
    from smbus2 import SMBus
    I2C_AVAILABLE = True
except ImportError:
    I2C_AVAILABLE = False
    print("ATTENZIONE: smbus2 non disponibile, usando orario di sistema")


class RTCManager:
    """Gestisce l'RTC DS3231 tramite I2C"""

    DS3231_ADDRESS = 0x68

    def __init__(self, bus_number: int = 1):
        """
        Inizializza il gestore RTC

        Args:
            bus_number: Numero del bus I2C (default 1 per Raspberry Pi)
        """
        self.bus_number = bus_number
        self.bus = None

        if I2C_AVAILABLE:
            try:
                self.bus = SMBus(bus_number)
                print("RTC DS3231 inizializzato correttamente")
            except Exception as e:
                print(f"Errore inizializzazione RTC: {e}")
                self.bus = None

    def _bcd_to_int(self, bcd: int) -> int:
        """Converte BCD in intero"""
        return ((bcd >> 4) * 10) + (bcd & 0x0F)

    def _int_to_bcd(self, value: int) -> int:
        """Converte intero in BCD"""
        return ((value // 10) << 4) | (value % 10)

    def read_datetime(self) -> datetime:
        """
        Legge data e ora dall'RTC

        Returns:
            datetime: Data e ora corrente (da RTC o sistema)
        """
        if not self.bus:
            return datetime.now()

        try:
            # Legge 7 byte dall'RTC (secondi, minuti, ore, giorno settimana, giorno, mese, anno)
            data = self.bus.read_i2c_block_data(self.DS3231_ADDRESS, 0x00, 7)

            second = self._bcd_to_int(data[0])
            minute = self._bcd_to_int(data[1])
            hour = self._bcd_to_int(data[2] & 0x3F)  # Maschera per formato 24h
            day = self._bcd_to_int(data[4])
            month = self._bcd_to_int(data[5] & 0x1F)  # Maschera per il mese
            year = self._bcd_to_int(data[6]) + 2000

            return datetime(year, month, day, hour, minute, second)
        except Exception as e:
            print(f"Errore lettura RTC: {e}")
            return datetime.now()

    def write_datetime(self, dt: datetime):
        """
        Scrive data e ora nell'RTC

        Args:
            dt: datetime da scrivere nell'RTC
        """
        if not self.bus:
            print("RTC non disponibile")
            return

        try:
            data = [
                self._int_to_bcd(dt.second),
                self._int_to_bcd(dt.minute),
                self._int_to_bcd(dt.hour),
                self._int_to_bcd(dt.weekday() + 1),  # 1-7
                self._int_to_bcd(dt.day),
                self._int_to_bcd(dt.month),
                self._int_to_bcd(dt.year - 2000)
            ]

            self.bus.write_i2c_block_data(self.DS3231_ADDRESS, 0x00, data)
            print(f"RTC aggiornato: {dt.strftime('%Y-%m-%d %H:%M:%S')}")
        except Exception as e:
            print(f"Errore scrittura RTC: {e}")

    @staticmethod
    def detect_dst(dt: datetime) -> bool:
        """
        Rileva se è attiva l'ora legale (DST) europea
        Ultimo domenica di marzo alle 3:00 -> ultimo domenica di ottobre alle 3:00

        Args:
            dt: datetime da verificare

        Returns:
            bool: True se ora legale, False se ora solare
        """
        month = dt.month
        day = dt.day
        weekday = dt.weekday()  # 0 = Monday, 6 = Sunday
        hour = dt.hour

        # Novembre-Febbraio: sempre ora solare
        if month in [11, 12, 1, 2]:
            return False

        # Aprile-Settembre: sempre ora legale
        if month in [4, 5, 6, 7, 8, 9]:
            return True

        # Marzo: verifica se dopo l'ultima domenica alle 3:00
        if month == 3:
            # Trova l'ultima domenica del mese
            last_sunday = max([d for d in range(25, 32)
                             if datetime(dt.year, 3, d).weekday() == 6])

            if day < last_sunday:
                return False
            elif day == last_sunday:
                return hour >= 3
            else:
                return True

        # Ottobre: verifica se prima dell'ultima domenica alle 3:00
        if month == 10:
            last_sunday = max([d for d in range(25, 32)
                             if datetime(dt.year, 10, d).weekday() == 6])

            if day < last_sunday:
                return True
            elif day == last_sunday:
                return hour < 3
            else:
                return False

        return False

    def get_adjusted_datetime(self) -> Tuple[datetime, int, int, int]:
        """
        Ottiene data/ora corretta per DST

        Returns:
            Tuple: (datetime_adjusted, weekday, is_dst, year_offset)
        """
        dt = self.read_datetime()
        is_dst = self.detect_dst(dt)

        # Se ora legale, sottrai 1 ora per ottenere l'ora solare
        if is_dst:
            dt = dt - timedelta(hours=1)

        weekday = dt.weekday()

        # Calcolo year_offset per compatibilità con protocollo esistente
        year_low = dt.year % 100
        year_offset = 100 - year_low if year_low > 93 else 0

        return dt, weekday, int(is_dst), year_offset

    def get_temperature(self) -> float:
        """
        Legge la temperatura dal sensore integrato del DS3231

        Returns:
            float: Temperatura in gradi Celsius
        """
        if not self.bus:
            return 0.0

        try:
            msb = self.bus.read_byte_data(self.DS3231_ADDRESS, 0x11)
            lsb = self.bus.read_byte_data(self.DS3231_ADDRESS, 0x12)

            temp = msb + (lsb >> 6) * 0.25
            if msb & 0x80:  # Temperatura negativa
                temp = temp - 256

            return temp
        except Exception as e:
            print(f"Errore lettura temperatura: {e}")
            return 0.0

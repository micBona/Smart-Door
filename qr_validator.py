"""
Modulo per la validazione dei QR code
Implementa tutta la logica di verifica temporale e permessi
"""

from datetime import datetime, timedelta
from typing import Tuple, Optional, List
import calendar


class QRValidator:
    """Valida i QR code secondo le regole definite"""

    # Mesi per calcolo dimensione
    MONTH_DAYS = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]

    # Festività italiane (mese, giorno)
    HOLIDAYS = [
        (1, 1),   # Capodanno
        (1, 6),   # Epifania
        (4, 25),  # Liberazione
        (5, 1),   # Festa del Lavoro
        (6, 2),   # Festa della Repubblica
        (8, 15),  # Ferragosto
        (11, 1),  # Ognissanti
        (12, 8),  # Immacolata
        (12, 25), # Natale
    ]

    def __init__(self, tolerance_minutes: int = 15):
        """
        Inizializza il validatore

        Args:
            tolerance_minutes: Tolleranza in minuti per finestre orarie
        """
        self.tolerance_minutes = tolerance_minutes
        self.db_access_cnt = 0

    @staticmethod
    def parse_qr_token(qr_data: str) -> Optional[dict]:
        """
        Parsing del QR code decriptato

        Args:
            qr_data: Dati QR decriptati

        Returns:
            dict: Dati parsati o None se invalido
        """
        try:
            tokens = qr_data.split(' ')

            if not tokens or len(tokens[0]) != 8:
                return None

            header = tokens[0]

            # Estrai ID messaggio (primi 2 caratteri)
            msg_id = header[:2]

            result = {
                'msg_id': msg_id,
                'raw_header': header,
                'tokens': tokens[1:] if len(tokens) > 1 else []
            }

            # Parse specifico per tipo P1 (accesso normale)
            if msg_id == 'P1' and len(header) == 8:
                # Estrai ID persona (caratteri 2-5)
                id_chars = [ord(header[i]) - 33 for i in range(2, 5)]
                identifier = (id_chars[0] << 12) | (id_chars[1] << 6) | id_chars[2]

                # Estrai counter (caratteri 5-8)
                cnt_chars = [ord(header[i]) - 33 for i in range(5, 8)]
                counter = (cnt_chars[0] << 12) | (cnt_chars[1] << 6) | cnt_chars[2]

                result['identifier'] = identifier
                result['counter'] = counter

            # Parse per configurazione
            elif msg_id == 'CO':
                result['config_token'] = tokens[1] if len(tokens) > 1 else None

            return result

        except Exception as e:
            print(f"Errore parsing QR: {e}")
            return None

    @staticmethod
    def parse_access_token(token: str) -> Optional[dict]:
        """
        Parsing di un singolo token di accesso

        Args:
            token: Token di 21 caratteri

        Returns:
            dict: Dati del token parsati
        """
        if len(token) != 21:
            return None

        try:
            # Flags (carattere 11)
            flags = ord(token[11]) - 33
            D = (flags >> 4) & 1  # Date validity
            T = (flags >> 3) & 1  # Time validity
            W = (flags >> 2) & 1  # Weekday validity
            H = (flags >> 1) & 1  # Holiday exclusion
            M = flags & 1         # Specific day

            result = {
                'flags': {'D': D, 'T': T, 'W': W, 'H': H, 'M': M}
            }

            # Parse date (caratteri 0-5)
            if D:
                start_year = (ord(token[0]) - 33) + 2000
                start_month = ord(token[1]) - 33
                start_day = ord(token[2]) - 33

                end_year = (ord(token[3]) - 33) + 2000
                end_month = ord(token[4]) - 33
                end_day = ord(token[5]) - 33

                result['start_date'] = (start_year, start_month, start_day)
                result['end_date'] = (end_year, end_month, end_day)

            # Parse time (caratteri 6-7)
            if T:
                start_slot = ord(token[6]) - 33
                end_slot = ord(token[7]) - 33

                result['start_time'] = (start_slot // 2, 30 if start_slot % 2 else 0)
                result['end_time'] = (end_slot // 2, 30 if end_slot % 2 else 0)

            # Parse weekdays (caratteri 8-9)
            if W:
                feriali = ord(token[8]) - 33  # Lun-Sab
                festivi = ord(token[9]) - 33  # Domenica

                result['weekday_mask'] = feriali
                result['sunday_allowed'] = festivi == 1

            # Parse specific day (carattere 10)
            if M:
                result['specific_day'] = ord(token[10]) - 33

            # Parse gate data (caratteri 12-20)
            result['gate_data'] = token[12:21]

            return result

        except Exception as e:
            print(f"Errore parsing token: {e}")
            return None

    def compare_dates(self, date1: Tuple, date2: Tuple,
                     subtract_tolerance: bool = False) -> bool:
        """
        Confronta due date (date1 <= date2)

        Args:
            date1: (year, month, day, hour, minute)
            date2: (year, month, day, hour, minute)
            subtract_tolerance: Se True, sottrae tolleranza da date1

        Returns:
            bool: True se date1 <= date2
        """
        y1, m1, d1, h1, min1 = date1
        y2, m2, d2, h2, min2 = date2

        # Sottrai tolleranza se richiesto
        if subtract_tolerance:
            dt1 = datetime(y1, m1, d1, h1, min1)
            dt1 -= timedelta(minutes=self.tolerance_minutes)
            y1, m1, d1, h1, min1 = dt1.year, dt1.month, dt1.day, dt1.hour, dt1.minute

        # Confronto gerarchico
        if y1 != y2:
            return y1 < y2
        if m1 != m2:
            return m1 < m2
        if d1 != d2:
            return d1 < d2
        if h1 != h2:
            return h1 < h2
        return min1 <= min2

    def check_time_window(self, current_time: Tuple[int, int],
                         start_time: Tuple[int, int],
                         end_time: Tuple[int, int]) -> bool:
        """
        Verifica se l'orario corrente è nella finestra consentita

        Args:
            current_time: (hour, minute)
            start_time: (hour, minute)
            end_time: (hour, minute)

        Returns:
            bool: True se nell'intervallo (con tolleranza)
        """
        h, m = current_time
        hs, ms = start_time
        he, me = end_time

        # Applica tolleranza
        dt_start = datetime(2000, 1, 1, hs, ms) - timedelta(minutes=self.tolerance_minutes)
        hs, ms = dt_start.hour, dt_start.minute

        dt_end = datetime(2000, 1, 1, he, me) + timedelta(minutes=self.tolerance_minutes)
        he, me = dt_end.hour, dt_end.minute

        # Gestione finestra che attraversa mezzanotte
        if (he, me) < (hs, ms):
            # Finestra tipo 22:00 - 02:00
            return (h, m) >= (hs, ms) or (h, m) <= (he, me)
        else:
            # Finestra normale tipo 08:00 - 18:00
            return (hs, ms) <= (h, m) <= (he, me)

    @staticmethod
    def calculate_easter(year: int) -> Tuple[int, int]:
        """
        Calcola la data di Pasqua usando l'algoritmo di Gauss

        Args:
            year: Anno

        Returns:
            Tuple: (month, day) - mese 1-based
        """
        a = year % 19
        b = year % 4
        c = year % 7
        d = (19 * a + 24) % 30
        e = (2 * b + 4 * c + 6 * d + 5) % 7

        if d + e < 10:
            return (3, d + e + 22)  # Marzo
        else:
            return (4, d + e - 9)   # Aprile

    def is_holiday(self, dt: datetime) -> bool:
        """
        Verifica se la data è festiva

        Args:
            dt: datetime da verificare

        Returns:
            bool: True se festività
        """
        # Verifica festività fisse
        if (dt.month, dt.day) in self.HOLIDAYS:
            return True

        # Verifica Pasqua e Pasquetta
        easter_month, easter_day = self.calculate_easter(dt.year)

        if dt.month == easter_month and dt.day == easter_day:
            return True  # Pasqua

        # Pasquetta (giorno dopo Pasqua)
        easter_date = datetime(dt.year, easter_month, easter_day)
        pasquetta = easter_date + timedelta(days=1)

        if dt.month == pasquetta.month and dt.day == pasquetta.day:
            return True

        return False

    def validate_access_token(self, token_data: dict, current_dt: datetime) -> bool:
        """
        Valida un singolo token di accesso

        Args:
            token_data: Dati del token parsati
            current_dt: datetime corrente

        Returns:
            bool: True se accesso consentito
        """
        flags = token_data['flags']

        # Verifica validità date
        if flags['D']:
            start_date = token_data['start_date']
            end_date = token_data['end_date']

            current_tuple = (current_dt.year, current_dt.month, current_dt.day,
                           current_dt.hour, current_dt.minute)
            start_tuple = (start_date[0], start_date[1], start_date[2], 0, 0)
            end_tuple = (end_date[0], end_date[1], end_date[2], 23, 59)

            # Verifica se la data corrente è nel range
            if not self.compare_dates(start_tuple, current_tuple, subtract_tolerance=True):
                return False

            if not self.compare_dates(current_tuple, end_tuple):
                return False

        # Verifica validità oraria
        if flags['T']:
            if not self.check_time_window(
                (current_dt.hour, current_dt.minute),
                token_data['start_time'],
                token_data['end_time']
            ):
                return False

        # Verifica giorno settimana
        if flags['W']:
            weekday = current_dt.weekday()  # 0=Monday, 6=Sunday

            if weekday == 6:  # Domenica
                if not token_data['sunday_allowed']:
                    return False
            else:
                # Lun=bit 0, Mar=bit 1, ..., Sab=bit 5
                mask = token_data['weekday_mask']

                # Se mask != 64 (tutti i giorni), verifica il bit specifico
                if mask != 64:
                    bit_position = weekday  # 0-5 per Lun-Sab
                    if not (mask & (1 << bit_position)):
                        return False

        # Verifica giorno specifico
        if flags['M']:
            if current_dt.day != token_data['specific_day']:
                return False

        # Verifica esclusione festività (H=0 significa escludi festività)
        if flags['H'] == 0:
            if self.is_holiday(current_dt):
                return False

        return True

    def validate_qr_access(self, qr_data: dict, current_dt: datetime) -> Tuple[bool, Optional[dict]]:
        """
        Valida completa del QR code per accesso

        Args:
            qr_data: Dati QR parsati
            current_dt: datetime corrente

        Returns:
            Tuple: (access_granted, access_info)
        """
        if qr_data['msg_id'] != 'P1':
            return False, None

        identifier = qr_data['identifier']
        counter = qr_data['counter']

        # Verifica counter (se != 0, deve essere >= dbAccessCnt)
        if counter != 0 and counter < self.db_access_cnt:
            print(f"Counter non valido: {counter} < {self.db_access_cnt}")
            return False, None

        # Valida ogni token di accesso
        for token_str in qr_data['tokens']:
            token_data = self.parse_access_token(token_str)

            if token_data and self.validate_access_token(token_data, current_dt):
                # Accesso garantito, estrai dati gate
                return True, {
                    'identifier': identifier,
                    'counter': counter,
                    'gate_data': token_data['gate_data'],
                    'timestamp': current_dt
                }

        return False, None

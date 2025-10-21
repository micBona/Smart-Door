"""
Modulo per la gestione della comunicazione RS485
Ottimizzato per comunicazione seriale su Raspberry Pi
"""

import serial
import time
from typing import Optional

try:
    import RPi.GPIO as GPIO
    GPIO_AVAILABLE = True
except ImportError:
    GPIO_AVAILABLE = False
    print("ATTENZIONE: RPi.GPIO non disponibile")


class RS485Manager:
    """Gestisce la comunicazione RS485 con controllo DE/RE"""

    def __init__(self, port: str = '/dev/serial0', baudrate: int = 250000,
                 enable_pin: int = 4, timeout: float = 1.0):
        """
        Inizializza il gestore RS485

        Args:
            port: Porta seriale (default /dev/serial0 per Raspberry Pi)
            baudrate: Velocità comunicazione (default 250000)
            enable_pin: Pin GPIO per controllo DE/RE (default 4)
            timeout: Timeout lettura in secondi
        """
        self.port = port
        self.baudrate = baudrate
        self.enable_pin = enable_pin
        self.timeout = timeout
        self.serial = None

        # Inizializza GPIO per controllo direzione
        if GPIO_AVAILABLE:
            try:
                GPIO.setmode(GPIO.BCM)
                GPIO.setup(self.enable_pin, GPIO.OUT)
                GPIO.output(self.enable_pin, GPIO.LOW)  # Modalità ricezione
                print(f"GPIO {self.enable_pin} configurato per RS485")
            except Exception as e:
                print(f"Errore configurazione GPIO: {e}")

        # Inizializza porta seriale
        try:
            self.serial = serial.Serial(
                port=self.port,
                baudrate=self.baudrate,
                bytesize=serial.EIGHTBITS,
                parity=serial.PARITY_NONE,
                stopbits=serial.STOPBITS_ONE,
                timeout=self.timeout
            )
            print(f"Porta seriale {self.port} aperta a {self.baudrate} baud")
        except Exception as e:
            print(f"Errore apertura porta seriale: {e}")
            self.serial = None

    def set_transmit_mode(self):
        """Imposta modalità trasmissione (DE/RE HIGH)"""
        if GPIO_AVAILABLE:
            GPIO.output(self.enable_pin, GPIO.HIGH)
        time.sleep(0.001)  # Breve delay per stabilizzazione

    def set_receive_mode(self):
        """Imposta modalità ricezione (DE/RE LOW)"""
        if GPIO_AVAILABLE:
            GPIO.output(self.enable_pin, GPIO.LOW)
        time.sleep(0.001)

    def transmit(self, data: str, delay_ms: int = 50) -> bool:
        """
        Trasmette dati su RS485

        Args:
            data: Stringa da trasmettere
            delay_ms: Delay in millisecondi prima e dopo trasmissione

        Returns:
            bool: True se trasmissione riuscita
        """
        if not self.serial or not self.serial.is_open:
            print("Porta seriale non disponibile")
            return False

        try:
            time.sleep(delay_ms / 1000.0)
            self.set_transmit_mode()
            time.sleep(delay_ms / 1000.0)

            # Trasmetti dati
            self.serial.write(data.encode('utf-8'))
            self.serial.write(b'\x00')  # Terminatore null
            self.serial.flush()

            time.sleep(delay_ms / 1000.0)
            self.set_receive_mode()
            time.sleep(delay_ms / 1000.0)

            return True
        except Exception as e:
            print(f"Errore trasmissione RS485: {e}")
            self.set_receive_mode()
            return False

    def receive(self, timeout_ms: int = 1000) -> Optional[str]:
        """
        Riceve dati da RS485

        Args:
            timeout_ms: Timeout in millisecondi

        Returns:
            str: Dati ricevuti o None
        """
        if not self.serial or not self.serial.is_open:
            return None

        try:
            self.set_receive_mode()
            original_timeout = self.serial.timeout
            self.serial.timeout = timeout_ms / 1000.0

            data = self.serial.read_until(b'\x00')
            self.serial.timeout = original_timeout

            if data:
                # Rimuovi il terminatore null
                return data.rstrip(b'\x00').decode('utf-8', errors='ignore')
            return None
        except Exception as e:
            print(f"Errore ricezione RS485: {e}")
            return None

    def transmit_with_ack(self, data: str, max_retries: int = 2,
                         ack_timeout_ms: int = 6000) -> bool:
        """
        Trasmette dati e attende ACK

        Args:
            data: Dati da trasmettere
            max_retries: Numero massimo di tentativi
            ack_timeout_ms: Timeout attesa ACK in millisecondi

        Returns:
            bool: True se ACK ricevuto
        """
        for attempt in range(max_retries):
            if self.transmit(data):
                # Attendi ACK
                start_time = time.time()
                while (time.time() - start_time) < (ack_timeout_ms / 1000.0):
                    response = self.receive(timeout_ms=100)
                    if response and response.strip() == "ACK":
                        print(f"ACK ricevuto al tentativo {attempt + 1}")
                        return True
                    time.sleep(0.05)

                print(f"Tentativo {attempt + 1}: ACK non ricevuto")
            else:
                print(f"Tentativo {attempt + 1}: trasmissione fallita")

        return False

    def send_toggle_signal(self, count: int = 3, delay_ms: int = 100):
        """
        Invia segnale di toggle (per compatibilità con vecchio protocollo)

        Args:
            count: Numero di toggle
            delay_ms: Delay tra toggle
        """
        for _ in range(count):
            self.set_transmit_mode()
            time.sleep(delay_ms / 1000.0)
            self.set_receive_mode()
            time.sleep(delay_ms / 1000.0)

    def flush_input(self):
        """Svuota buffer di input"""
        if self.serial and self.serial.is_open:
            self.serial.reset_input_buffer()

    def flush_output(self):
        """Svuota buffer di output"""
        if self.serial and self.serial.is_open:
            self.serial.reset_output_buffer()

    def close(self):
        """Chiude la connessione seriale e rilascia GPIO"""
        if self.serial and self.serial.is_open:
            self.serial.close()
            print("Porta seriale chiusa")

        if GPIO_AVAILABLE:
            try:
                GPIO.cleanup(self.enable_pin)
            except:
                pass

    def __del__(self):
        """Distruttore per pulizia risorse"""
        self.close()

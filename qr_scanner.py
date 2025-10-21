"""
Modulo per la scansione e decodifica di QR code
Ottimizzato per Raspberry Pi Zero con Camera Module CSI

HARDWARE RICHIESTO:
- Raspberry Pi Camera Module v1.3, v2 o HQ Camera
- Connessione via connettore CSI (NON USB)
- Camera abilitata in raspi-config (Legacy Camera)
"""

import cv2
from pyzbar import pyzbar
from typing import Optional, Tuple
import threading
import time
from queue import Queue


class QRScanner:
    """
    Scanner QR code ottimizzato per Raspberry Pi

    Utilizza la Camera Module collegata al connettore CSI.
    OpenCV accede alla camera tramite /dev/video0
    """

    def __init__(self, camera_id: int = 0, resolution: Tuple[int, int] = (640, 480)):
        """
        Inizializza lo scanner QR

        Args:
            camera_id: ID della camera (default 0 per Camera Module CSI)
            resolution: Risoluzione (larghezza, altezza) - 640x480 ottimale per Pi Zero

        Note:
            La Camera Module deve essere:
            - Collegata al connettore CSI
            - Abilitata in raspi-config
            - Rilevata da: vcgencmd get_camera
        """
        self.camera_id = camera_id
        self.resolution = resolution
        self.camera = None
        self.running = False
        self.qr_queue = Queue(maxsize=10)
        self.scan_thread = None

        # Inizializza camera
        self._init_camera()

    def _init_camera(self) -> bool:
        """
        Inizializza la camera

        Returns:
            bool: True se inizializzazione riuscita
        """
        try:
            self.camera = cv2.VideoCapture(self.camera_id)

            if not self.camera.isOpened():
                print("Errore: impossibile aprire la camera")
                return False

            # Imposta risoluzione ridotta per performance su Pi Zero
            self.camera.set(cv2.CAP_PROP_FRAME_WIDTH, self.resolution[0])
            self.camera.set(cv2.CAP_PROP_FRAME_HEIGHT, self.resolution[1])

            # Riduce FPS per risparmiare CPU
            self.camera.set(cv2.CAP_PROP_FPS, 15)

            # Ottimizzazioni per Pi Zero
            self.camera.set(cv2.CAP_PROP_BUFFERSIZE, 1)

            print(f"Camera inizializzata: {self.resolution[0]}x{self.resolution[1]}")
            return True
        except Exception as e:
            print(f"Errore inizializzazione camera: {e}")
            return False

    def _scan_loop(self):
        """Loop di scansione in thread separato"""
        while self.running:
            try:
                ret, frame = self.camera.read()

                if not ret:
                    time.sleep(0.1)
                    continue

                # Converti in scala di grigi per performance migliori
                gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)

                # Decodifica QR code
                qr_codes = pyzbar.decode(gray)

                for qr_code in qr_codes:
                    try:
                        # Estrae dati come stringa
                        qr_data = qr_code.data.decode('utf-8')

                        # Aggiungi alla coda se non piena
                        if not self.qr_queue.full():
                            self.qr_queue.put({
                                'data': qr_data,
                                'type': qr_code.type,
                                'timestamp': time.time()
                            })
                    except Exception as e:
                        print(f"Errore decodifica QR: {e}")

                # Breve pausa per ridurre carico CPU
                time.sleep(0.05)

            except Exception as e:
                print(f"Errore nel loop di scansione: {e}")
                time.sleep(0.1)

    def start_scanning(self):
        """Avvia la scansione in background"""
        if self.running:
            print("Scansione già attiva")
            return

        if not self.camera or not self.camera.isOpened():
            if not self._init_camera():
                return

        self.running = True
        self.scan_thread = threading.Thread(target=self._scan_loop, daemon=True)
        self.scan_thread.start()
        print("Scansione QR avviata")

    def stop_scanning(self):
        """Ferma la scansione"""
        self.running = False
        if self.scan_thread:
            self.scan_thread.join(timeout=2.0)
        print("Scansione QR fermata")

    def get_qr_code(self, timeout: float = 0.1) -> Optional[dict]:
        """
        Ottiene il prossimo QR code dalla coda

        Args:
            timeout: Timeout in secondi

        Returns:
            dict: Dati QR code o None
        """
        try:
            return self.qr_queue.get(timeout=timeout)
        except:
            return None

    def scan_once(self) -> Optional[str]:
        """
        Scansiona un singolo frame per QR code

        Returns:
            str: Dati QR code o None
        """
        if not self.camera or not self.camera.isOpened():
            if not self._init_camera():
                return None

        try:
            ret, frame = self.camera.read()
            if not ret:
                return None

            gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
            qr_codes = pyzbar.decode(gray)

            if qr_codes:
                return qr_codes[0].data.decode('utf-8')
            return None
        except Exception as e:
            print(f"Errore scansione singola: {e}")
            return None

    def clear_queue(self):
        """Svuota la coda dei QR code"""
        while not self.qr_queue.empty():
            try:
                self.qr_queue.get_nowait()
            except:
                break

    def release(self):
        """Rilascia la camera"""
        self.stop_scanning()

        if self.camera:
            self.camera.release()
            self.camera = None
            print("Camera rilasciata")

    def __del__(self):
        """Distruttore"""
        self.release()

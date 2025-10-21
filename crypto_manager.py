"""
Modulo per la gestione della crittografia AES-256-CBC
Ottimizzato per Raspberry Pi Zero
"""

from Crypto.Cipher import AES
from Crypto.Util.Padding import pad, unpad
import hashlib


class CryptoManager:
    """Gestisce operazioni di crittografia e decrittografia"""

    def __init__(self, key: str, iv: str):
        """
        Inizializza il gestore crittografico

        Args:
            key: Chiave AES-256 (32 caratteri hex)
            iv: Vettore di inizializzazione (16 caratteri)
        """
        self.key = bytes.fromhex(key) if len(key) == 32 else key.encode('utf-8')
        self.iv = iv.encode('utf-8')[:16]

    def encrypt(self, plaintext: str) -> bytes:
        """
        Cripta il testo usando AES-256-CBC

        Args:
            plaintext: Testo in chiaro da criptare

        Returns:
            bytes: Testo criptato
        """
        cipher = AES.new(self.key, AES.MODE_CBC, self.iv)
        padded_data = pad(plaintext.encode('utf-8'), AES.block_size)
        return cipher.encrypt(padded_data)

    def decrypt(self, ciphertext_hex: str) -> str:
        """
        Decripta il testo da formato hex

        Args:
            ciphertext_hex: Testo criptato in formato hex

        Returns:
            str: Testo decriptato o stringa vuota se errore
        """
        try:
            ciphertext = bytes.fromhex(ciphertext_hex)
            cipher = AES.new(self.key, AES.MODE_CBC, self.iv)
            decrypted = cipher.decrypt(ciphertext)
            return unpad(decrypted, AES.block_size).decode('utf-8')
        except Exception as e:
            print(f"Errore decrittografia: {e}")
            return ""

    def encrypt_to_hex(self, plaintext: str) -> str:
        """
        Cripta e converte in formato hex

        Args:
            plaintext: Testo in chiaro

        Returns:
            str: Testo criptato in formato hex
        """
        encrypted = self.encrypt(plaintext)
        return encrypted.hex().upper()

    @staticmethod
    def md5_hash(text: str) -> str:
        """
        Calcola hash MD5 del testo

        Args:
            text: Testo da hashare

        Returns:
            str: Hash MD5 in formato hex uppercase
        """
        return hashlib.md5(text.encode('utf-8')).hexdigest().upper()

    def update_key(self, new_key: str):
        """
        Aggiorna la chiave di crittografia

        Args:
            new_key: Nuova chiave (può essere password che verrà hashata)
        """
        if len(new_key) == 32:
            self.key = bytes.fromhex(new_key)
        else:
            # Hash della password con MD5 per ottenere 32 caratteri hex
            hashed = self.md5_hash(new_key)
            self.key = bytes.fromhex(hashed)

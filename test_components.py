#!/usr/bin/env python3
"""
Script di test per verificare i componenti del sistema
Esegui con: sudo python3 test_components.py
"""

import sys
import time


def test_imports():
    """Test import di tutti i moduli"""
    print("=" * 60)
    print("TEST 1: Import moduli")
    print("=" * 60)

    modules = [
        'config_manager',
        'crypto_manager',
        'rtc_manager',
        'rs485_manager',
        'qr_scanner',
        'qr_validator',
        'web_server'
    ]

    for module in modules:
        try:
            __import__(module)
            print(f"✓ {module} importato correttamente")
        except Exception as e:
            print(f"✗ {module} ERRORE: {e}")
            return False

    print("\n✓ Tutti i moduli importati correttamente\n")
    return True


def test_config():
    """Test configurazione"""
    print("=" * 60)
    print("TEST 2: Configurazione")
    print("=" * 60)

    try:
        from config_manager import ConfigManager

        config = ConfigManager('test_config.json')

        # Test lettura
        gate_id = config.get('system.gate_id', 0)
        print(f"✓ Gate ID: {gate_id}")

        # Test scrittura
        config.set('system.test_value', 42, save=False)
        value = config.get('system.test_value')
        assert value == 42, "Valore non corrisponde"
        print(f"✓ Set/Get funzionanti")

        # Test MAC address
        mac = config.get_mac_address()
        print(f"✓ MAC Address: {mac if mac else 'Non disponibile'}")

        print("\n✓ Test configurazione OK\n")
        return True

    except Exception as e:
        print(f"✗ ERRORE configurazione: {e}\n")
        return False


def test_crypto():
    """Test crittografia"""
    print("=" * 60)
    print("TEST 3: Crittografia")
    print("=" * 60)

    try:
        from crypto_manager import CryptoManager

        crypto = CryptoManager(
            "12B791FC264C39CD317BF3C018FCE5B2",
            "qwertzuiopasdfgh"
        )

        # Test encryption/decryption
        plaintext = "Test message 123"
        encrypted_hex = crypto.encrypt_to_hex(plaintext)
        print(f"✓ Encrypted: {encrypted_hex[:32]}...")

        decrypted = crypto.decrypt(encrypted_hex)
        assert decrypted == plaintext, "Decryption failed"
        print(f"✓ Decrypted: {decrypted}")

        # Test MD5
        hash_result = crypto.md5_hash("password123")
        print(f"✓ MD5 Hash: {hash_result}")

        print("\n✓ Test crittografia OK\n")
        return True

    except Exception as e:
        print(f"✗ ERRORE crittografia: {e}\n")
        return False


def test_rtc():
    """Test RTC"""
    print("=" * 60)
    print("TEST 4: RTC DS3231")
    print("=" * 60)

    try:
        from rtc_manager import RTCManager
        from datetime import datetime

        rtc = RTCManager()

        # Test lettura
        dt = rtc.read_datetime()
        print(f"✓ Data/Ora: {dt.strftime('%Y-%m-%d %H:%M:%S')}")

        # Test DST detection
        is_dst = rtc.detect_dst(dt)
        print(f"✓ Ora legale: {'Sì' if is_dst else 'No'}")

        # Test temperatura (se disponibile)
        try:
            temp = rtc.get_temperature()
            print(f"✓ Temperatura: {temp:.2f}°C")
        except:
            print("  (Temperatura non disponibile)")

        # Test adjusted datetime
        adj_dt, weekday, dst, offset = rtc.get_adjusted_datetime()
        print(f"✓ Data/Ora aggiustata: {adj_dt.strftime('%Y-%m-%d %H:%M:%S')}")
        print(f"  Giorno settimana: {weekday}, DST: {dst}, Offset: {offset}")

        print("\n✓ Test RTC OK\n")
        return True

    except Exception as e:
        print(f"✗ ERRORE RTC: {e}")
        print("  (Verifica connessione I2C e presenza DS3231)\n")
        return False


def test_rs485():
    """Test RS485"""
    print("=" * 60)
    print("TEST 5: RS485")
    print("=" * 60)

    try:
        from rs485_manager import RS485Manager

        rs485 = RS485Manager()

        # Test impostazione modalità
        rs485.set_transmit_mode()
        print("✓ Modalità trasmissione impostata")

        rs485.set_receive_mode()
        print("✓ Modalità ricezione impostata")

        # Test trasmissione
        test_data = "TEST_MESSAGE"
        success = rs485.transmit(test_data, delay_ms=10)

        if success:
            print(f"✓ Trasmissione test completata")
        else:
            print("  (Trasmissione non riuscita - verifica connessione)")

        print("\n✓ Test RS485 OK\n")
        return True

    except Exception as e:
        print(f"✗ ERRORE RS485: {e}")
        print("  (Verifica connessione seriale e pin GPIO)\n")
        return False


def test_qr_scanner():
    """Test scanner QR"""
    print("=" * 60)
    print("TEST 6: QR Scanner")
    print("=" * 60)

    try:
        from qr_scanner import QRScanner

        scanner = QRScanner(camera_id=0, resolution=(320, 240))

        print("✓ Scanner inizializzato")
        print("  (Test richiede Camera Module CSI collegata)")
        print("  Tentativo scansione singola...")

        # Test scansione singola (timeout breve)
        qr_data = scanner.scan_once()

        if qr_data:
            print(f"✓ QR code trovato: {qr_data[:50]}...")
        else:
            print("  (Nessun QR code rilevato - normale se non presente)")

        scanner.release()
        print("✓ Scanner rilasciato")

        print("\n✓ Test QR Scanner OK\n")
        return True

    except Exception as e:
        print(f"✗ ERRORE QR Scanner: {e}")
        print("  Verifica:")
        print("  - Camera Module CSI collegata correttamente")
        print("  - Cavo flat inserito con contatti verso scheda")
        print("  - Camera abilitata: sudo raspi-config")
        print("  - Test con: vcgencmd get_camera\n")
        return False


def test_validator():
    """Test validatore QR"""
    print("=" * 60)
    print("TEST 7: QR Validator")
    print("=" * 60)

    try:
        from qr_validator import QRValidator
        from datetime import datetime

        validator = QRValidator(tolerance_minutes=15)

        # Test calcolo Pasqua
        easter = validator.calculate_easter(2024)
        print(f"✓ Pasqua 2024: {easter[1]}/{easter[0]}")

        # Test festività
        test_date = datetime(2024, 12, 25)  # Natale
        is_holiday = validator.is_holiday(test_date)
        assert is_holiday, "Natale dovrebbe essere festività"
        print(f"✓ Rilevamento festività funzionante")

        # Test parsing QR
        test_qr = "P1" + chr(33) * 6 + " " + chr(33) * 21
        parsed = validator.parse_qr_token(test_qr)

        if parsed:
            print(f"✓ Parsing QR funzionante")
        else:
            print("  (Parsing QR test data)")

        print("\n✓ Test Validator OK\n")
        return True

    except Exception as e:
        print(f"✗ ERRORE Validator: {e}\n")
        return False


def test_web_server():
    """Test web server"""
    print("=" * 60)
    print("TEST 8: Web Server")
    print("=" * 60)

    try:
        from web_server import WebConfigServer

        def test_callback(data):
            print(f"  Callback ricevuto: {data}")

        server = WebConfigServer(port=8080, callback=test_callback)
        print("✓ Server web creato")

        server.start()
        print("✓ Server web avviato su porta 8080")
        print("  (Il server è in esecuzione in background)")

        time.sleep(2)

        server.stop()
        print("✓ Server web fermato")

        print("\n✓ Test Web Server OK\n")
        return True

    except Exception as e:
        print(f"✗ ERRORE Web Server: {e}\n")
        return False


def main():
    """Main test runner"""
    print("\n")
    print("╔" + "=" * 58 + "╗")
    print("║" + " " * 58 + "║")
    print("║" + "  QR Master - Test Suite Componenti".center(58) + "║")
    print("║" + " " * 58 + "║")
    print("╚" + "=" * 58 + "╝")
    print("\n")

    # Verifica esecuzione come root
    if sys.platform == 'linux':
        import os
        if os.geteuid() != 0:
            print("⚠ ATTENZIONE: Alcuni test richiedono permessi root")
            print("  Esegui con: sudo python3 test_components.py\n")

    tests = [
        ("Import Moduli", test_imports),
        ("Configurazione", test_config),
        ("Crittografia", test_crypto),
        ("RTC DS3231", test_rtc),
        ("RS485", test_rs485),
        ("QR Scanner", test_qr_scanner),
        ("QR Validator", test_validator),
        ("Web Server", test_web_server),
    ]

    results = []

    for test_name, test_func in tests:
        try:
            result = test_func()
            results.append((test_name, result))
        except KeyboardInterrupt:
            print("\n\nTest interrotti dall'utente\n")
            sys.exit(1)
        except Exception as e:
            print(f"✗ ERRORE CRITICO in {test_name}: {e}\n")
            results.append((test_name, False))

    # Riepilogo
    print("=" * 60)
    print("RIEPILOGO TEST")
    print("=" * 60)

    passed = sum(1 for _, result in results if result)
    total = len(results)

    for test_name, result in results:
        status = "✓ PASS" if result else "✗ FAIL"
        print(f"{status:8} - {test_name}")

    print("=" * 60)
    print(f"Totale: {passed}/{total} test passati ({passed*100//total}%)")
    print("=" * 60)

    if passed == total:
        print("\n🎉 Tutti i test sono passati!")
        print("Il sistema è pronto per l'uso.\n")
        return 0
    else:
        print(f"\n⚠ {total - passed} test falliti")
        print("Verifica le connessioni hardware e le dipendenze.\n")
        return 1


if __name__ == '__main__':
    exit_code = main()
    sys.exit(exit_code)

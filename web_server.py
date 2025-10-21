"""
Web server per configurazione del sistema
Interfaccia web minimale ottimizzata per Raspberry Pi Zero
"""

from flask import Flask, request, render_template_string
import json
import threading


class WebConfigServer:
    """Server web per configurazione"""

    HTML_TEMPLATE = '''
<!DOCTYPE HTML>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
input::-webkit-outer-spin-button,
input::-webkit-inner-spin-button {
  opacity: 1;
  margin: 0;
}

body {font-family: Arial, Helvetica, sans-serif;}
* {box-sizing: border-box;}

input[type=number] {
  -moz-appearance: textfield;
  width: 100%;
  padding: 12px;
  border: 1px solid #ccc;
  border-radius: 4px;
  box-sizing: border-box;
  margin-top: 6px;
  margin-bottom: 16px;
  resize: vertical;
}

input[type=text], select, textarea {
  width: 100%;
  padding: 12px;
  border: 1px solid #ccc;
  border-radius: 4px;
  box-sizing: border-box;
  margin-top: 6px;
  margin-bottom: 16px;
  resize: vertical;
}

input[type=datetime-local], select, textarea {
  width: 100%;
  padding: 12px;
  border: 1px solid #ccc;
  border-radius: 4px;
  box-sizing: border-box;
  margin-top: 6px;
  margin-bottom: 16px;
  resize: vertical;
}

input[type=submit] {
  background-color: #04AA6D;
  color: white;
  padding: 12px 20px;
  border: none;
  border-radius: 4px;
  cursor: pointer;
}

input[type=submit]:hover {
  background-color: #45a049;
}

.container {
  border-radius: 5px;
  background-color: #f2f2f2;
  padding: 20px;
}
</style>
<title>Raspberry Pi QR Master - Configuration</title>
</head>
<body>
<h3>Raspberry Pi QR Master - Configuration</h3>
<div class="container">
  <form action="/config" method="post">
    <label for="ssid">SSID WiFi SLAVE:</label>
    <input type="text" name="ssid" maxlength="32">

    <label for="password">PASSWORD WiFi SLAVE:</label>
    <input type="text" name="password" maxlength="32">

    <label for="broker">MQTT BROKER:</label>
    <input type="text" name="broker" maxlength="64">

    <label for="datetime">Data e Ora:</label>
    <input type="datetime-local" name="datetime">

    <label for="gates">Porte gestite dal Master (1 - 50):</label>
    <input type="number" name="gates" value="1" min="1" max="50">

    <label for="qr_password">Password QR Code:</label>
    <input type="text" name="qr_password" maxlength="32">

    <input type="submit" value="Submit">
  </form>
</div>
{% if message %}
<div class="container" style="margin-top: 20px; background-color: #d4edda;">
  <p style="color: #155724;">{{ message }}</p>
  <a href="/">Return to Configuration</a>
</div>
{% endif %}
</body>
</html>
'''

    def __init__(self, port: int = 80, callback=None):
        """
        Inizializza il server web

        Args:
            port: Porta HTTP (default 80)
            callback: Funzione chiamata alla ricezione configurazione
        """
        self.port = port
        self.callback = callback
        self.app = Flask(__name__)
        self.server_thread = None
        self.running = False

        # Setup routes
        @self.app.route('/')
        def index():
            return render_template_string(self.HTML_TEMPLATE, message=None)

        @self.app.route('/config', methods=['POST'])
        def config():
            try:
                config_data = {
                    'ssid': request.form.get('ssid', ''),
                    'password': request.form.get('password', ''),
                    'broker': request.form.get('broker', ''),
                    'datetime': request.form.get('datetime', ''),
                    'gates': request.form.get('gates', '1'),
                    'qr_password': request.form.get('qr_password', '')
                }

                # Callback per processare configurazione
                if self.callback:
                    self.callback(config_data)

                return render_template_string(
                    self.HTML_TEMPLATE,
                    message='Configurazione ricevuta con successo!'
                )
            except Exception as e:
                return render_template_string(
                    self.HTML_TEMPLATE,
                    message=f'Errore: {str(e)}'
                )

    def start(self):
        """Avvia il server web in thread separato"""
        if self.running:
            print("Server già in esecuzione")
            return

        def run_server():
            try:
                # Disabilita logging di Flask per ridurre output
                import logging
                log = logging.getLogger('werkzeug')
                log.setLevel(logging.ERROR)

                self.app.run(
                    host='0.0.0.0',
                    port=self.port,
                    debug=False,
                    threaded=True
                )
            except Exception as e:
                print(f"Errore server web: {e}")

        self.running = True
        self.server_thread = threading.Thread(target=run_server, daemon=True)
        self.server_thread.start()
        print(f"Server web avviato sulla porta {self.port}")

    def stop(self):
        """Ferma il server web"""
        self.running = False
        # Flask non supporta graceful shutdown in modo semplice
        # Il thread daemon verrà terminato all'uscita del programma
        print("Server web fermato")

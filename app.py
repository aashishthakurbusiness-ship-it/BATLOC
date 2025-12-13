import serial
import json
import time
from flask import Flask, render_template
from flask_socketio import SocketIO
from threading import Thread, Lock

# ================= CONFIG =================
SERIAL_PORT = 'COM7'        # CHANGE if needed
BAUD_RATE = 115200
SERIAL_TIMEOUT = 1

# ================= FLASK ==================
app = Flask(__name__)
app.config['SECRET_KEY'] = 'batloc_secure'

socketio = SocketIO(
    app,
    cors_allowed_origins="*",
    async_mode="threading"
)

# ================= SERIAL =================
ser = None
ser_lock = Lock()

# Cached data (prevents UI flicker)
latest_data = {
    "MODE": "WAITING",
    "DIST": 0.0,
    "BT_RSSI": 0,
    "LORA_RSSI": 0,
    "TILT": 0,
    "SHOCK": 0,
    "BUZZER": 0
}

# ================= FUNCTIONS ==============

def init_serial():
    global ser
    try:
        ser = serial.Serial(
            SERIAL_PORT,
            BAUD_RATE,
            timeout=SERIAL_TIMEOUT
        )
        time.sleep(2)  # ESP32 reset delay
        print(f"✅ Connected to Receiver on {SERIAL_PORT}")
    except Exception as e:
        ser = None
        print(f"❌ Serial Connection Failed: {e}")

def read_serial_loop():
    global ser, latest_data
    while True:
        with ser_lock:
            if ser and ser.is_open and ser.in_waiting:
                try:
                    line = ser.readline().decode('utf-8', errors='ignore').strip()

                    # Expect JSON from ESP32
                    if line.startswith('{') and line.endswith('}'):
                        data = json.loads(line)
                        latest_data.update(data)
                        socketio.emit('update_data', latest_data)

                except Exception as e:
                    print(f"⚠️ Serial Read Error: {e}")

        time.sleep(0.05)

# ================= SOCKET EVENTS ===========

@socketio.on('activate_buzzer')
def handle_buzzer(_):
    global ser
    print("🔔 BUZZER command received")
    with ser_lock:
        if ser and ser.is_open:
            try:
                ser.write(b"BUZZ\n")
                print("➡️ BUZZ sent to ESP32")
            except Exception as e:
                print(f"❌ Serial Write Error: {e}")

@socketio.on('deactivate_buzzer')
def stop_buzzer(_):
    global ser
    print("🔕 BUZZER OFF command received")
    with ser_lock:
        if ser and ser.is_open:
            try:
                ser.write(b"BUZZ_OFF\n")
            except Exception as e:
                print(f"❌ Serial Write Error: {e}")

# ================= ROUTES ==================

@app.route('/')
def index():
    return render_template('dashboard.html')

# ================= MAIN ====================

if __name__ == "__main__":
    init_serial()

    serial_thread = Thread(target=read_serial_loop, daemon=True)
    serial_thread.start()

    print("🚀 Dashboard live at http://127.0.0.1:5000")

    socketio.run(
        app,
        host="0.0.0.0",
        port=5000,
        debug=False,          # 🔴 MUST be False
        use_reloader=False   # 🔴 CRITICAL for COM ports
    )

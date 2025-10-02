# recv_to_wav.py
import socket, wave, struct

SR = 16000      # must match ESP sample rate
CH = 1
SW = 2          # 16-bit

HOST = ''       # 0.0.0.0
PORT = 5000
OUT  = 'capture.wav'

with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind((HOST, PORT))
    s.listen(1)
    print(f'Listening on {PORT}…')
    conn, addr = s.accept()
    print('Connected:', addr)

    with conn, wave.open(OUT, 'wb') as wf:
        wf.setnchannels(CH)
        wf.setsampwidth(SW)   # 2 bytes
        wf.setframerate(SR)

        while True:
            data = conn.recv(4096)  # your ESP sends raw int16 LE PCM
            if not data:
                break
            wf.writeframesraw(data)

    print('Saved', OUT)


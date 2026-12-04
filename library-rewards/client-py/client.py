import os, socket, time

HOST = os.getenv("SERVER_HOST", "server-py")
PORT = int(os.getenv("SERVER_PORT", "5002"))
USER = os.getenv("STUDENT", "student_py")

def ask(msg, retries=3):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)   # UDP
    s.settimeout(3)
    for attempt in range(retries):
        try:
            s.sendto(msg.encode(), (HOST, PORT))
            data, _ = s.recvfrom(4096)
            return data.decode()
        except socket.timeout:
            print(f"No reply (UDP packet may be lost), retry {attempt+1}/{retries}", flush=True)
    return None

time.sleep(5)
while True:
    print("\n--- My points ---", flush=True)
    print(ask(f"GET {USER}"), flush=True)
    print("--- Ranking ---", flush=True)
    print(ask("RANK"), flush=True)
    time.sleep(10)

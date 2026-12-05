import os, socket

HOST = os.getenv("SERVER_HOST", "server-py")
PORT = int(os.getenv("SERVER_PORT", "5002"))
USER = os.getenv("STUDENT", "student_py")

def ask(msg, retries=3):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)   # UDP
    s.settimeout(3)
    try:
        for attempt in range(retries):
            try:
                s.sendto(msg.encode(), (HOST, PORT))
                data, _ = s.recvfrom(4096)
                return data.decode()
            except (socket.timeout, socket.gaierror):
                print(f"No reply (UDP packet may be lost), retry {attempt+1}/{retries}")
        return "ERROR|no reply from server"
    finally:
        s.close()

def say(reply):
    tag, _, text = reply.partition("|")
    print(f"[{tag}] {text}")

def show_points():
    reply = ask(f"GET {USER}")
    parts = reply.split("|")
    if len(parts) != 5:
        say(reply)
        return
    user, points, stamp, medal, status = parts
    where = "INSIDE the library" if status == "IN" else "outside the library"
    print(f"{user}: {points} points | medal: {medal} | {where} | last change {stamp}")

while True:
    print(f"\n=== Library Rewards: {USER} ===")
    print("1. Enter library (start earning points)")
    print("2. Exit library (stop earning, points are kept)")
    print("3. Check my points")
    print("4. Show ranking")
    print("5. Quit this program")
    try:
        choice = input("Choose 1-5: ").strip()
    except EOFError:
        break
    if choice == "1":
        say(ask(f"ENTER {USER}"))
    elif choice == "2":
        say(ask(f"EXIT {USER}"))
    elif choice == "3":
        show_points()
    elif choice == "4":
        print(ask("RANK"))
    elif choice == "5":
        break
    else:
        print("Please choose 1 to 5.")

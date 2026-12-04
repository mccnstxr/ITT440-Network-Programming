import os, socket, threading, time
import mysql.connector

DB = dict(host=os.getenv("DB_HOST", "db"),
          user=os.getenv("MYSQL_USER"),
          password=os.getenv("MYSQL_PASSWORD"),
          database=os.getenv("MYSQL_DATABASE"))
MY_USERS = os.getenv("MY_USERS", "student_py,student_py2").split(",")
PORT = int(os.getenv("PORT", "5002"))
INTERVAL = 30
MEDALS = ["Gold", "Silver", "Bronze"]

def connect():
    while True:
        try:
            return mysql.connector.connect(**DB)
        except mysql.connector.Error as e:
            print("DB not ready, retrying...", e, flush=True)
            time.sleep(3)

def update_points():
    while True:
        time.sleep(INTERVAL)
        conn = connect()
        cur = conn.cursor()
        for u in MY_USERS:
            cur.execute("UPDATE user_scores SET points = points + 10 WHERE user = %s", (u,))
        conn.commit()
        cur.close()
        conn.close()
        print("Updated +10 for", MY_USERS, flush=True)

def get_ranking():
    conn = connect()
    cur = conn.cursor()
    cur.execute("SELECT user, points, datetime_stamp FROM user_scores ORDER BY points DESC, user ASC")
    rows = cur.fetchall()
    cur.close()
    conn.close()
    return rows

def handle(msg):
    rows = get_ranking()          # server reads the DB first
    parts = msg.strip().split()
    if len(parts) == 2 and parts[0] == "GET":
        for i, (u, p, t) in enumerate(rows):
            if u == parts[1]:
                medal = MEDALS[i] if i < 3 else "None"
                return f"{u}|{p}|{t}|{medal}"
        return "ERROR|unknown user"
    if parts and parts[0] == "RANK":
        return "\n".join(f"{i+1}. {u} - {p} pts - {MEDALS[i] if i < 3 else '-'}"
                         for i, (u, p, t) in enumerate(rows))
    return "ERROR|bad request"

connect().close()   # wait until DB is ready
threading.Thread(target=update_points, daemon=True).start()

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)   # UDP
sock.bind(("0.0.0.0", PORT))
print(f"Python UDP server listening on {PORT}", flush=True)
while True:
    data, addr = sock.recvfrom(1024)
    sock.sendto(handle(data.decode()).encode(), addr)

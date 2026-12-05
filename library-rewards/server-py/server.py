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
    # only students who are INSIDE the library earn points
    while True:
        time.sleep(INTERVAL)
        conn = connect()
        cur = conn.cursor()
        inside = 0
        for u in MY_USERS:
            cur.execute("UPDATE user_scores SET points = points + 10 "
                        "WHERE user = %s AND in_library = 1", (u,))
            inside += cur.rowcount
        conn.commit()
        cur.close()
        conn.close()
        print(f"Updated +10 for {inside} student(s) inside the library", flush=True)

def get_ranking():
    conn = connect()
    cur = conn.cursor()
    cur.execute("SELECT user, points, datetime_stamp, in_library "
                "FROM user_scores ORDER BY points DESC, user ASC")
    rows = cur.fetchall()
    cur.close()
    conn.close()
    return rows

def set_status(user, inside):
    if user not in MY_USERS:
        return "ERROR|not my student"
    conn = connect()
    cur = conn.cursor()
    cur.execute("SELECT in_library FROM user_scores WHERE user = %s", (user,))
    row = cur.fetchone()
    if row is None:
        result = "ERROR|unknown user"
    elif bool(row[0]) == inside:
        result = f"OK|{user} is already {'inside' if inside else 'outside'} the library"
    else:
        cur.execute("UPDATE user_scores SET in_library = %s WHERE user = %s",
                    (1 if inside else 0, user))
        conn.commit()
        result = f"OK|{user} {'entered' if inside else 'left'} the library"
    cur.close()
    conn.close()
    return result

def handle(msg):
    parts = msg.strip().split()
    if len(parts) == 2 and parts[0] == "ENTER":
        return set_status(parts[1], True)
    if len(parts) == 2 and parts[0] == "EXIT":
        return set_status(parts[1], False)
    rows = get_ranking()          # server reads the DB first
    if len(parts) == 2 and parts[0] == "GET":
        for i, (u, p, t, inside) in enumerate(rows):
            if u == parts[1]:
                medal = MEDALS[i] if i < 3 else "None"
                return f"{u}|{p}|{t}|{medal}|{'IN' if inside else 'OUT'}"
        return "ERROR|unknown user"
    if parts and parts[0] == "RANK":
        return "\n".join(
            f"{i+1}. {u} - {p} pts - {MEDALS[i] if i < 3 else '-'} - "
            f"{'in library' if inside else 'outside'}"
            for i, (u, p, t, inside) in enumerate(rows))
    return "ERROR|bad request"

connect().close()   # wait until DB is ready
threading.Thread(target=update_points, daemon=True).start()

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)   # UDP
sock.bind(("0.0.0.0", PORT))
print(f"Python UDP server listening on {PORT}", flush=True)
while True:
    data, addr = sock.recvfrom(1024)
    sock.sendto(handle(data.decode()).encode(), addr)

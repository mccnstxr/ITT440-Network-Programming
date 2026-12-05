#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/socket.h>

static const char *HOST, *USER;
static int PORT;

static void ask(const char *msg, char *reply, size_t n) {
    struct addrinfo hints = {0}, *res;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;                  /* TCP */
    char p[8];
    snprintf(p, sizeof p, "%d", PORT);
    if (getaddrinfo(HOST, p, &hints, &res) != 0) {
        snprintf(reply, n, "ERROR|cannot find server");
        return;
    }
    int s = socket(res->ai_family, res->ai_socktype, 0);
    if (connect(s, res->ai_addr, res->ai_addrlen) < 0) {
        snprintf(reply, n, "ERROR|cannot connect to server");
        close(s);
        freeaddrinfo(res);
        return;
    }
    send(s, msg, strlen(msg), 0);
    size_t total = 0;
    ssize_t r;
    while (total < n - 1 && (r = recv(s, reply + total, n - 1 - total, 0)) > 0)
        total += r;
    reply[total] = 0;
    close(s);
    freeaddrinfo(res);
}

static void say(char *reply) {
    char *bar = strchr(reply, '|');
    if (bar) { *bar = 0; printf("[%s] %s\n", reply, bar + 1); }
    else printf("%s\n", reply);
}

static void show_points(void) {
    char msg[128], reply[2048];
    char user[64], points[16], stamp[64], medal[16], status[8];
    snprintf(msg, sizeof msg, "GET %s", USER);
    ask(msg, reply, sizeof reply);
    if (sscanf(reply, "%63[^|]|%15[^|]|%63[^|]|%15[^|]|%7s",
               user, points, stamp, medal, status) == 5)
        printf("%s: %s points | medal: %s | %s | last change %s\n", user, points, medal,
               strcmp(status, "IN") == 0 ? "INSIDE the library" : "outside the library", stamp);
    else
        say(reply);
}

int main(void) {
    HOST = getenv("SERVER_HOST") ? getenv("SERVER_HOST") : "server-c";
    const char *ps = getenv("SERVER_PORT");
    PORT = ps ? atoi(ps) : 5001;
    USER = getenv("STUDENT") ? getenv("STUDENT") : "student_c";

    char line[32], msg[128], reply[2048];
    for (;;) {
        printf("\n=== Library Rewards: %s ===\n", USER);
        printf("1. Enter library (start earning points)\n");
        printf("2. Exit library (stop earning, points are kept)\n");
        printf("3. Check my points\n");
        printf("4. Show ranking\n");
        printf("5. Quit this program\n");
        printf("Choose 1-5: ");
        fflush(stdout);
        if (!fgets(line, sizeof line, stdin)) break;
        int choice = atoi(line);
        if (choice == 1) {
            snprintf(msg, sizeof msg, "ENTER %s", USER);
            ask(msg, reply, sizeof reply);
            say(reply);
        } else if (choice == 2) {
            snprintf(msg, sizeof msg, "EXIT %s", USER);
            ask(msg, reply, sizeof reply);
            say(reply);
        } else if (choice == 3) {
            show_points();
        } else if (choice == 4) {
            ask("RANK", reply, sizeof reply);
            printf("%s\n", reply);
        } else if (choice == 5) {
            break;
        } else {
            printf("Please choose 1 to 5.\n");
        }
    }
    return 0;
}

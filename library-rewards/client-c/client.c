#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/socket.h>

static void ask(const char *host, int port, const char *msg) {
    struct addrinfo hints = {0}, *res;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;                  /* TCP */
    char p[8];
    snprintf(p, sizeof p, "%d", port);
    if (getaddrinfo(host, p, &hints, &res) != 0) { puts("DNS error"); return; }
    int s = socket(res->ai_family, res->ai_socktype, 0);
    if (connect(s, res->ai_addr, res->ai_addrlen) < 0) {
        perror("connect");
    } else {
        send(s, msg, strlen(msg), 0);
        char buf[2048];
        ssize_t r;
        while ((r = recv(s, buf, sizeof buf - 1, 0)) > 0) {
            buf[r] = 0;
            printf("%s", buf);
        }
        printf("\n");
    }
    fflush(stdout);
    close(s);
    freeaddrinfo(res);
}

int main(void) {
    const char *host = getenv("SERVER_HOST") ? getenv("SERVER_HOST") : "server-c";
    const char *ps = getenv("SERVER_PORT");
    int port = ps ? atoi(ps) : 5001;
    const char *user = getenv("STUDENT") ? getenv("STUDENT") : "student_c";
    char msg[128];

    sleep(5);
    for (;;) {
        printf("\n--- My points ---\n");
        snprintf(msg, sizeof msg, "GET %s", user);
        ask(host, port, msg);
        printf("--- Ranking ---\n");
        ask(host, port, "RANK");
        sleep(10);
    }
}

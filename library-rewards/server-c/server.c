#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <mariadb/mysql.h>

static const char *MEDALS[3] = {"Gold", "Silver", "Bronze"};

static MYSQL *db_connect(void) {
    for (;;) {
        MYSQL *c = mysql_init(NULL);
        if (mysql_real_connect(c, getenv("DB_HOST"), getenv("MYSQL_USER"),
                               getenv("MYSQL_PASSWORD"), getenv("MYSQL_DATABASE"),
                               3306, NULL, 0))
            return c;
        fprintf(stderr, "DB not ready: %s\n", mysql_error(c));
        fflush(stderr);
        mysql_close(c);
        sleep(3);
    }
}

/* background thread: +10 points every 30s, only for students INSIDE the library */
static void *updater(void *arg) {
    (void)arg;
    const char *users = getenv("MY_USERS");
    for (;;) {
        sleep(30);
        MYSQL *c = db_connect();
        char copy[256], *save;
        unsigned long long inside = 0;
        strncpy(copy, users, sizeof(copy) - 1);
        copy[sizeof(copy) - 1] = 0;
        for (char *u = strtok_r(copy, ",", &save); u; u = strtok_r(NULL, ",", &save)) {
            char q[256];
            snprintf(q, sizeof q,
                     "UPDATE user_scores SET points = points + 10 "
                     "WHERE user = '%s' AND in_library = 1", u);
            if (mysql_query(c, q))
                fprintf(stderr, "Update error: %s\n", mysql_error(c));
            else
                inside += mysql_affected_rows(c);
        }
        mysql_close(c);
        printf("Updated +10 for %llu student(s) inside the library\n", inside);
        fflush(stdout);
    }
    return NULL;
}

/* this server may only change its own students */
static int is_mine(const char *user) {
    char copy[256], *save;
    strncpy(copy, getenv("MY_USERS"), sizeof(copy) - 1);
    copy[sizeof(copy) - 1] = 0;
    for (char *u = strtok_r(copy, ",", &save); u; u = strtok_r(NULL, ",", &save))
        if (strcmp(u, user) == 0) return 1;
    return 0;
}

static void set_status(const char *user, int inside, char *out, size_t n) {
    if (!is_mine(user)) { snprintf(out, n, "ERROR|not my student"); return; }
    MYSQL *c = db_connect();
    if (mysql_query(c, "SELECT user, in_library FROM user_scores")) {
        snprintf(out, n, "ERROR|db");
        mysql_close(c);
        return;
    }
    MYSQL_RES *res = mysql_store_result(c);
    MYSQL_ROW row;
    int found = 0, current = 0;
    while ((row = mysql_fetch_row(res))) {
        if (strcmp(row[0], user) == 0) { found = 1; current = atoi(row[1]); }
    }
    mysql_free_result(res);
    if (!found) {
        snprintf(out, n, "ERROR|unknown user");
    } else if (current == inside) {
        snprintf(out, n, "OK|%s is already %s the library", user, inside ? "inside" : "outside");
    } else {
        char q[256];
        snprintf(q, sizeof q, "UPDATE user_scores SET in_library = %d WHERE user = '%s'",
                 inside, user);
        if (mysql_query(c, q))
            snprintf(out, n, "ERROR|db");
        else
            snprintf(out, n, "OK|%s %s the library", user, inside ? "entered" : "left");
    }
    mysql_close(c);
}

/* server reads the DB first, then builds the reply */
static void handle(const char *msg, char *out, size_t n) {
    char cmd[16] = {0}, arg[64] = {0};
    sscanf(msg, "%15s %63s", cmd, arg);
    if (strcmp(cmd, "ENTER") == 0) { set_status(arg, 1, out, n); return; }
    if (strcmp(cmd, "EXIT") == 0)  { set_status(arg, 0, out, n); return; }
    int is_rank = strcmp(cmd, "RANK") == 0;
    int is_get = strcmp(cmd, "GET") == 0;

    MYSQL *c = db_connect();
    if (mysql_query(c, "SELECT user, points, datetime_stamp, in_library FROM user_scores "
                       "ORDER BY points DESC, user ASC")) {
        snprintf(out, n, "ERROR|db");
        mysql_close(c);
        return;
    }
    MYSQL_RES *res = mysql_store_result(c);
    MYSQL_ROW row;
    int i = 0, found = 0;
    out[0] = 0;
    while ((row = mysql_fetch_row(res))) {
        int inside = atoi(row[3]);
        if (is_rank) {
            char line[200];
            snprintf(line, sizeof line, "%d. %s - %s pts - %s - %s\n", i + 1, row[0], row[1],
                     i < 3 ? MEDALS[i] : "-", inside ? "in library" : "outside");
            strncat(out, line, n - strlen(out) - 1);
        } else if (is_get && strcmp(row[0], arg) == 0) {
            snprintf(out, n, "%s|%s|%s|%s|%s", row[0], row[1], row[2],
                     i < 3 ? MEDALS[i] : "None", inside ? "IN" : "OUT");
            found = 1;
        }
        i++;
    }
    if (!is_rank && !found)
        snprintf(out, n, "%s", is_get ? "ERROR|unknown user" : "ERROR|bad request");
    mysql_free_result(res);
    mysql_close(c);
}

int main(void) {
    mysql_library_init(0, NULL, NULL);
    mysql_close(db_connect());            /* wait until DB is ready */

    pthread_t t;
    pthread_create(&t, NULL, updater, NULL);
    pthread_detach(t);

    const char *p = getenv("PORT");
    int port = p ? atoi(p) : 5001;

    int s = socket(AF_INET, SOCK_STREAM, 0);          /* TCP */
    int yes = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = INADDR_ANY;
    a.sin_port = htons(port);
    if (bind(s, (struct sockaddr *)&a, sizeof a) < 0) { perror("bind"); return 1; }
    listen(s, 5);
    printf("C TCP server listening on %d\n", port);
    fflush(stdout);

    for (;;) {
        int cfd = accept(s, NULL, NULL);
        if (cfd < 0) continue;
        char buf[256];
        ssize_t r = recv(cfd, buf, sizeof buf - 1, 0);
        if (r > 0) {
            buf[r] = 0;
            char out[2048];
            handle(buf, out, sizeof out);
            send(cfd, out, strlen(out), 0);
        }
        close(cfd);
    }
}

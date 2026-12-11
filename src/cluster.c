//логика кластера

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <arpa/inet.h>

#include "cluster.h"
#include "peers.h"
#include "net.h"
#include "log.h"

static int    sock;
static int    my_port;
static time_t start_time;

void cluster_init(int s, int port)
{
    sock       = s;
    my_port    = port;
    start_time = time(NULL);
}

// заготовка сообщения: тип, наш порт, наше состояние
static void prepare(struct msg *m, int type)
{
    memset(m, 0, sizeof *m);
    m->type   = type;
    m->port   = my_port;
    m->uptime = time(NULL) - start_time;
    m->npeers = peers_count();
}

void cluster_send(int type, uint32_t ip, uint16_t port, const char *text)
{
    struct msg m;
    prepare(&m, type);
    snprintf(m.text, sizeof m.text, "%s", text);
    net_send(sock, ip, port, &m);
}

void cluster_join(uint32_t ip, uint16_t port)
{
    if (ip == htonl(INADDR_LOOPBACK) && port == my_port) {
        LOG("к самому себе подключаться не надо\n");
        return;
    }
    peers_add(ip, port);
    cluster_send(MSG_HELLO, ip, port, "");
}

void cluster_leave(void)
{
    for (int i = 0; i < MAX_PEERS; i++)
        if (peers[i].used)
            cluster_send(MSG_BYE, peers[i].ip, peers[i].port, "");
}

// WELCOME со списком всех, кого знаем (кроме самого новичка)
static void send_welcome(uint32_t ip, uint16_t port)
{
    struct msg m;
    prepare(&m, MSG_WELCOME);

    for (int i = 0; i < MAX_PEERS; i++) {
        if (!peers[i].used)
            continue;
        if (peers[i].ip == ip && peers[i].port == port)
            continue;
        m.list[m.count].ip   = peers[i].ip;
        m.list[m.count].port = peers[i].port;
        m.count++;
    }

    net_send(sock, ip, port, &m);
}

// пришёл список: с каждым, кого ещё не знаем, здороваемся
static void take_list(struct msg *m)
{
    if (m->count > MAX_PEERS)           // битый пакет
        return;

    for (int i = 0; i < m->count; i++) {
        uint32_t ip   = m->list[i].ip;
        uint16_t port = m->list[i].port;
        if (peers_find(ip, port) >= 0)
            continue;
        peers_add(ip, port);
        cluster_send(MSG_HELLO, ip, port, "");
    }
}

// чужой текст перед печатью: конец строки на месте, без управляющих символов
static void clean_text(char *s)
{
    s[TEXT_SIZE - 1] = 0;
    for (int i = 0; s[i] != 0; i++)
        if ((unsigned char)s[i] < 32)
            s[i] = '?';
}

void cluster_handle(struct msg *m, uint32_t ip, uint16_t port)
{
    if (m->type == MSG_BYE) {
        LOG("узел %d ушёл\n", port);
        peers_remove(ip, port);
        return;
    }

    int i = peers_seen(ip, port);
    if (i >= 0) {
        peers[i].uptime = m->uptime;
        peers[i].npeers = m->npeers;
    }

    switch (m->type) {
    case MSG_HELLO:
        LOG("узел %d вошёл\n", port);
        send_welcome(ip, port);
        break;
    case MSG_WELCOME:
        LOG("узел %d нас принял, в списке ещё %d\n", port, m->count);
        take_list(m);
        break;
    case MSG_PING:
        break;                              // peers_seen уже всё сделал
    case MSG_DATA:
        clean_text(m->text);
        LOG("[%d] %s\n", port, m->text);
        break;
    default:
        LOG("от %d непонятное сообщение, type=%d\n", port, m->type);
    }
}

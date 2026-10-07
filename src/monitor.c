//мониторинг

#include <stdio.h>
#include <time.h>

#include "monitor.h"
#include "peers.h"
#include "cluster.h"
#include "log.h"

static time_t last_ping;

void monitor_tick(void)
{
    time_t now = time(NULL);

    // раз в PING_INTERVAL шлём PING всем
    if (now - last_ping >= PING_INTERVAL) {
        last_ping = now;
        for (int i = 0; i < MAX_PEERS; i++)
            if (peers[i].used)
                cluster_send(MSG_PING, peers[i].ip, peers[i].port, "");
    }

    // кто сколько молчит
    for (int i = 0; i < MAX_PEERS; i++) {
        if (!peers[i].used)
            continue;
        long silent = now - peers[i].last_seen;

        if (silent >= DEAD_TIMEOUT) {
            peers[i].state = PEER_DEAD;
            LOG("узел %d умер, молчал %ld с\n", peers[i].port, silent);
            peers_remove(peers[i].ip, peers[i].port);
        } else if (silent >= SUSPECT_TIMEOUT && peers[i].state == PEER_ALIVE) {
            peers[i].state = PEER_SUSPECT;
            LOG("узел %d подозрительный, молчит %ld с\n", peers[i].port, silent);
        }
    }
}

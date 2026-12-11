#include <stdio.h>
#include <stdint.h>
#include <pthread.h>
#include <time.h>
#include <errno.h>
#include <netinet/in.h>

#include "udp.h"
#include "clients.h"
#include "activity.h"
#include "chat_functions.h"
#include "monitor.h"


static void monitor_sleep(void) {
    struct timespec delay = {
        .tv_sec = MONITOR_INTERVAL_MS / 1000,
        .tv_nsec = (MONITOR_INTERVAL_MS % 1000) * 1000000L
    };

    while (nanosleep(&delay, &delay) == -1) {
        if (errno != EINTR) break;
    }
}


void *monitor(void *arg) {
    int svr_sd = *(int *)arg;

    while (1) {
        pthread_rwlock_wrlock(&clients_lock);

        while (1) {
            client_t *client = earliest_deadline();
            if (client == NULL) break;

            uint64_t now = current_time_ms();
            if (client->deadline > now) break;

            if (client->activity_state == CLIENT_ACTIVE) {

                printf("[Monitor] Pinging %s\n", client->name);

                int rc = udp_socket_write(
                    svr_sd,
                    &client->addr,
                    "ping$",
                    5
                );

                if (rc == -1) perror("ping send failure");
                else {
                    mark_as_pinged(client);

                    send_message(svr_sd, &client->addr,
                                 "[Monitor ping] Warning: extended inactivity. "
                                 "Respond with 'ret-ping$' to indicate activity!"
                    );
                }
            }
            else if (client->activity_state == CLIENT_AWAITING_PING) {

                printf("[Monitor] Removing inactive client %s\n", client->name);

                struct sockaddr_in addr = client->addr;
                remove_inactive_client(svr_sd, &addr);
            }
        }

        pthread_rwlock_unlock(&clients_lock);

        monitor_sleep();
    }

    return NULL;
}
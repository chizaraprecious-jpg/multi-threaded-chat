#include <stdio.h>
#include <stdlib.h>
#include <netinet/in.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>

#include "udp.h"
#include "worker.h"
#include "monitor.h"

#include "chat_server.h"

void *listener(void *arg) {
    int *svr_sd = arg;
    struct sockaddr_in client_addr;

    char client_request[BUFFER_SIZE];

    while (1) {
        int rc = udp_socket_read(
            *svr_sd, 
            &client_addr, 
            client_request, 
            BUFFER_SIZE - 1
        );

        if (rc == -1) {
            perror("recvfrom() failure");
            continue;
        }
        
        // Executes only when bytes were received
        if (rc > 0) {
            // Ensure string is null-terminated
            client_request[rc] = '\0';

            request_context_t *context = malloc(sizeof(*context));
            if (context == NULL) {
                perror("malloc() failure");
                continue;
            }

            context->svr_sd = *svr_sd;
            context->clt_addr = client_addr;
            strcpy(context->clt_rq, client_request);

            pthread_t worker_tid;

            int err = pthread_create(&worker_tid, NULL, worker, context);
            if (err != 0) {
                fprintf(stderr, "pthread_create: %s\n", strerror(err));
                free(context);
                continue;
            }

            pthread_detach(worker_tid);
        }
    }

    return NULL;
}

int main(int argc, char *argv[]) {

    // This function opens a UDP socket,
    // binding it to all IP interfaces of this machine,
    // and port number SERVER_PORT
    // (See details of the function in udp.h)
    int sd = udp_socket_open(SERVER_PORT);
    if (sd == -1) return EXIT_FAILURE;

    printf("Server is listening on port %d\n", SERVER_PORT);

    pthread_t listener_tid;
    pthread_t monitor_tid;

    int err = pthread_create(&monitor_tid, NULL, monitor, &sd);

    if (err != 0) {
        fprintf(stderr, "Failed to create monitor thread: %s\n", strerror(err));

        close(sd);
        return EXIT_FAILURE;
    }

    err = pthread_create(&listener_tid, NULL, listener, &sd);
    if (err != 0) {
        fprintf(stderr, "Failed to create listener thread: %s\n", strerror(err));

        pthread_cancel(monitor_tid);
        pthread_join(monitor_tid, NULL);

        close(sd);
        return EXIT_FAILURE;
    }

    pthread_join(listener_tid, NULL);
    pthread_join(monitor_tid, NULL);

    close(sd);

    return 0;
}

#include <stdio.h>
#include <stdlib.h>
#include <netinet/in.h>
#include <pthread.h>
#include "udp.h"

typedef struct {
    int svr_sd; 
    struct sockaddr_in clt_addr;
    char clt_rq[BUFFER_SIZE];
} request_context_t;

void *worker(void *arg) {
    request_context_t *context = arg;

    char server_response[BUFFER_SIZE];

    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(context->clt_addr).sin_addr, client_ip, sizeof(client_ip));
    int client_port = ntohs((context->clt_addr).sin_port);

    snprintf(
        server_response, 
        BUFFER_SIZE, 
        "The server has received request from %s:%d: %s\n", 
        client_ip, client_port, context->clt_rq
    );

    int rc = udp_socket_write(
        context->svr_sd, 
        &context->clt_addr, 
        server_response, 
        strlen(server_response)
    );

    if (rc == -1) {
        perror("sendto() failure");
    }
    else {
        printf(
            "Request from %s:%d served...\n", 
            client_ip, client_port
        );
    }

    free(context);
    return NULL;
}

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
                perror("malloc failure");
                continue;
            }

            context->svr_sd = *svr_sd;
            context->clt_addr = client_addr;
            strcpy(context->clt_rq, client_request);

            pthread_t worker_tid;

            int rc = pthread_create(&worker_tid, NULL, worker, (void *)context);
            if (rc != 0) {
                fprintf(stderr, "pthread_create: %s\n", strerror(rc));
                free(context);
                continue;
            }

            pthread_detach(worker_tid);
        }
    }

    return NULL;
}

int main(int argc, char *argv[])
{

    // This function opens a UDP socket,
    // binding it to all IP interfaces of this machine,
    // and port number SERVER_PORT
    // (See details of the function in udp.h)
    int sd = udp_socket_open(SERVER_PORT);
    assert(sd > -1);

    printf("Server is listening on port %d\n", SERVER_PORT);

    pthread_t listener_tid;

    int rc = pthread_create(&listener_tid, NULL, listener, (void *)&sd);
    if (rc != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(rc));

        pthread_cancel(listener_tid);
        pthread_join(listener_tid, NULL);

        close(sd);
        return EXIT_FAILURE;
    }

    pthread_join(listener_tid, NULL);
    close(sd);

    return 0;
}
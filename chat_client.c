#include <stdio.h>
#include <stdlib.h>
#include <netinet/in.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>

#include "udp.h"

typedef struct {
    int clt_sd;
    struct sockaddr_in svr_addr;
    FILE *chat_file;
} client_context_t;

void *sender(void *arg) {
    client_context_t *context = arg;

    char client_request[BUFFER_SIZE];

    while (fgets(client_request, sizeof(client_request), stdin) != NULL) {
        // Remove trailing newline 
        // and replace with null character termination
        client_request[strcspn(client_request, "\n")] = '\0';
        
        // Wait for user input
        if (client_request[0] == '\0') continue;


        int rc = udp_socket_write(
            context->clt_sd, 
            &(context->svr_addr),
            client_request,
            strlen(client_request)
        );

        if (rc == -1) {
            perror("sendto() failure");
        }
    };

    return NULL;
}

void *listener(void *arg) {
    client_context_t *context = arg;
    struct sockaddr_in responder_addr;

    char server_response[BUFFER_SIZE];

    while (1) {
        int rc = udp_socket_read(
            context->clt_sd, 
            &responder_addr, 
            server_response, 
            BUFFER_SIZE - 1
        );

        if (rc == -1) {
            perror("recvfrom() failure");
            continue;
        }

        // Check if response came from the server
        if (
            responder_addr.sin_addr.s_addr != context->svr_addr.sin_addr.s_addr ||
            responder_addr.sin_port != context->svr_addr.sin_port
        ) continue;
        
        // Executes only when bytes are received
        if (rc > 0) {
            // Ensure string is null-terminated
            server_response[rc] = '\0';

            if (strcmp(server_response, "ping$") == 0) {
                fprintf(
                    context->chat_file,
                    "[Monitor ping] Warning: extended inactivity. "
                    "Respond with 'ret-ping$' to indicate activity!\n"
                );
            }
            else fprintf(context->chat_file, "%s\n", server_response);
            
            fflush(stdout);
            
            if (fflush(context->chat_file) == EOF) {
                perror("fflush() failure");
            }
        }
    }

    return NULL;
}

// client code
int main(int argc, char *argv[])
{
    // Checks a client port number has been supplied as a CLI argument
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <client_port_no.>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const int CLIENT_PORT = atoi(argv[1]);

    if (CLIENT_PORT < 1 || CLIENT_PORT > 65535) {
        fprintf(stderr, "Invalid port number\n");
        return EXIT_FAILURE;
    }

    int sd = udp_socket_open(CLIENT_PORT);
    if (sd == -1) return EXIT_FAILURE;

    struct sockaddr_in server_address;
    int rc = set_socket_addr(&server_address, "127.0.0.1", SERVER_PORT);
    if (rc == -1) {
        perror("failed to set server ip address and port");
        close(sd);
        return EXIT_FAILURE;
    }

    char chat_filename[64];

    snprintf(chat_filename, sizeof(chat_filename),
        "iChat_%d.txt", CLIENT_PORT
    );

    FILE *chat_file = fopen(chat_filename, "w");

    if (chat_file == NULL) {
        perror("fopen() failure");

        close(sd);

        return EXIT_FAILURE;
    }

    client_context_t context = {
        .clt_sd = sd,
        .svr_addr = server_address,
        .chat_file = chat_file
    };

    printf(
        "Chat client started on port %d\n"
        "Open another terminal and run:\n"
        "    tail -n +1 -f %s\n\n",
        CLIENT_PORT, chat_filename
    );

    fflush(stdout);

    pthread_t sender_tid, listener_tid;
    
    int err = pthread_create(&sender_tid, NULL, sender, (void *)&context);
    if (err != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(err));
        fclose(chat_file);
        close(sd);
        return EXIT_FAILURE;
    }

    err = pthread_create(&listener_tid, NULL, listener, (void *)&context);
    if (err != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(err));

        pthread_cancel(sender_tid);
        pthread_join(sender_tid, NULL);

        fclose(chat_file);
        close(sd);
        return EXIT_FAILURE;
    }

    pthread_join(sender_tid, NULL);
    pthread_cancel(listener_tid);
    pthread_join(listener_tid, NULL);
    fclose(chat_file);

    close(sd);

    return 0;
}
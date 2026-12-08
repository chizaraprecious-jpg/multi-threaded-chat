
#include <stdio.h>
#include <netinet/in.h>
#include <pthread.h>
#include "udp.h"

int main(int argc, char *argv[])
{

    // This function opens a UDP socket,
    // binding it to all IP interfaces of this machine,
    // and port number SERVER_PORT
    // (See details of the function in udp.h)
    int sd = udp_socket_open(SERVER_PORT);
    assert(sd > -1);

    // Server main loop
    while (1) 
    {
        // Storage for request and response messages
        char client_request[BUFFER_SIZE], server_response[BUFFER_SIZE];

        // Demo code (remove later)
        printf("Server is listening on port %d\n", SERVER_PORT);

        // Variable to store incoming client's IP address and port
        struct sockaddr_in client_address;
    
        // This function reads incoming client request from
        // the socket at sd.
        // (BUFFER_SIZE - 1) bytes/chars received from client
        // (See details of the function in udp.h)
        int rc = udp_socket_read(sd, &client_address, client_request, BUFFER_SIZE - 1);

        // Successfully received an incoming request
        if (rc > 0)
        {
            // '\0' used to fill the last character of client_request (char array of BUFFER_SIZE)
            // to ensure null-terminated string in the case where string length >= BUFFER_SIZE bytes
            client_request[rc] = '\0';

            // Demo code (remove later)
            // strcpy(server_response, "Hi, the server has received: ");
            // strcat(server_response, client_request);
            //strcat(server_response, "\n");

            // Converts from binary to human-readable IP string (read into client_ip)
            char client_ip[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &client_address.sin_addr, client_ip, sizeof(client_ip));

            // Identifies IP address and port number of client
            // Prints formatted string to server_response, truncating at BUFFER_SIZE length
            // to prevent overflow

            snprintf(
                server_response, 
                BUFFER_SIZE, 
                "The server has received request from %s:%d: %s\n", 
                client_ip, ntohs(client_address.sin_port), client_request
            );

            // This function writes back to the incoming client,
            // whose address is now available in client_address, 
            // through the socket at sd.
            // strlen(server_response) means only the meaningful characters 
            // of the response are sent, instead of 
            // all BUFFER_SIZE (1024) bytes of server_response
            // (See details of the function in udp.h)
            rc = udp_socket_write(sd, &client_address, server_response, strlen(server_response));

            // Demo code (remove later)
            printf("Request served...\n");
        }
    }

    return 0;
}
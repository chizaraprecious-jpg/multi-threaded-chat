#ifndef UDP_H
#define UDP_H

#define SERVER_PORT 12000
#define BUFFER_SIZE 1024

int set_socket_addr(struct sockaddr_in *addr, const char *ip, int port);

int udp_socket_open(int port);

int udp_socket_read(int sd, struct sockaddr_in *addr, char *buffer, int n);

int udp_socket_write(int sd, const struct sockaddr_in *addr, const char *buffer, int n);

#endif
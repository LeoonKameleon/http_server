#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>


void* client_thread(void* args) {
    int client = *(int*) args;
    free(args);
    char request[256] = {0};  
    recv(client, request, 256, 0);
    if (strncmp(request, "GET /", 5) == 0) {
        char* token = strtok(request+4, " ");
        if (strlen(++token) == 0) {
            token = "index.html";
        }

        char* content_type = "text/plain";
        if (strstr(token, ".html")) {
            content_type = "text/html";
        } else if (strstr(token, ".css")) {
            content_type = "text/css";
        } else if (strstr(token, ".js")) {
            content_type = "text/javascript";
        }

        FILE* file = fopen(token, "r");
        if (!file) {
            const char* not_found =
                "HTTP/1.0 404 Not Found\r\n"
                "Content-Type: text/plain\r\n\r\n"
                "404 Not Found";
            send(client, not_found, strlen(not_found), 0);
            close(client);
            return NULL;
        }
        char file_buffer[4096] = {0};
        size_t bytes = fread(file_buffer, 1, 4096, file);
        fclose(file);
        file_buffer[bytes] = '\0';
        char response[8192] = {0};
        snprintf(response, 8192,
            "%s\r\n%s: %s\r\n\r\n%s",
            "HTTP/1.0 200 OK",
            "Content-Type",
            content_type,
            file_buffer);
        send(client, response, strlen(response), 0);
    }
    close(client);
    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        printf("ERROR: Correct usage: %s <port>\n", argv[0]);
        return 1;
    }
    char* end;
    int port = (int) strtol(argv[1], &end, 10);
    if (*end != '\0' || port < 0 || port > 65535) {
        printf("ERROR: Invalid port value.\n");
        return 1;
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct in_addr internet_address;
    internet_address.s_addr = INADDR_ANY;

    struct sockaddr_in address;
    address.sin_family = AF_INET; 
    address.sin_port = htons(port);
    address.sin_addr = internet_address;

    int opt = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if (bind(sock, (struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("ERROR bind");
        if (errno == EADDRINUSE) {
            printf("ERROR: Port %d is already in use.\n", port);
        }
        close(sock);
        return 1;
    }

    listen(sock, 5);
    printf("Server started on port %d.\n", port);
    while (1) {
        int* client_sock = malloc(sizeof(int));
        *client_sock = accept(sock, NULL, NULL);
        pthread_t thread;
        pthread_create(&thread, NULL, client_thread, client_sock);
        pthread_detach(thread);
    }
    return 0;
}
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h> // system calls
#include <arpa/inet.h> // sockets
#include <pthread.h> // multi-threading

#define TCP_PORT 8080
#define UDP_PORT 8081
#define MAX_RECORDS 5

typedef struct {
    char host[50];
    char type[10];
    char value[50];
} Record;

Record dns_records[MAX_RECORDS] = {
    {"www.example.com", "A", "192.168.1.10"},
    {"mail.example.com", "A", "192.168.1.20"},
    {"web.example.com", "CNAME", "www.example.com"},
    {"example.com", "MX", "mail.example.com"},
    {"example.com", "NS", "ns1.example.com"}
};

int connected_clients = 0;
pthread_mutex_t clients_mutex = PTHREAD_MUTEX_INITIALIZER; // to prevent race condition

void* handle_tcp_client(void* arg) {
    int client_socket = *(int*)arg;
    free(arg);
    char buffer[256];
    
    while (1) {
        memset(buffer, 0, sizeof(buffer));
        int bytes_read = read(client_socket, buffer, sizeof(buffer) - 1);
        if (bytes_read <= 0) break;
        
        buffer[strcspn(buffer, "\r\n")] = 0;
        if (strcmp(buffer, "EXIT") == 0) break;
        
        char host[50] = {0}, type[10] = {0};
        sscanf(buffer, "%s %s", host, type);
        
        char* response = "Record not found";
        for (int i = 0; i < MAX_RECORDS; i++) {
            if (strcmp(dns_records[i].host, host) == 0 && strcmp(dns_records[i].type, type) == 0) {
                response = dns_records[i].value;
                break;
            }
        }
        write(client_socket, response, strlen(response));
    }
    
    pthread_mutex_lock(&clients_mutex);
    connected_clients--;
    pthread_mutex_unlock(&clients_mutex);
    close(client_socket);
    return NULL;
    // close the socket and end the thread
}

void* handle_udp_status(void* arg) {
    int udp_socket = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in server_addr, client_addr;
    
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(UDP_PORT);
    
    bind(udp_socket, (struct sockaddr*)&server_addr, sizeof(server_addr));
    
    char buffer[256];
    socklen_t client_len = sizeof(client_addr);
    
    while (1) {
        int n = recvfrom(udp_socket, buffer, sizeof(buffer)-1, 0, (struct sockaddr*)&client_addr, &client_len);
        buffer[n] = '\0';
        buffer[strcspn(buffer, "\r\n")] = 0;
        if (strcmp(buffer, "STATUS") == 0) {
            char response[256];
            pthread_mutex_lock(&clients_mutex);
            sprintf(response, "Server active. Connected clients: %d", connected_clients);
            pthread_mutex_unlock(&clients_mutex);
            sendto(udp_socket, response, strlen(response), 0, (struct sockaddr*)&client_addr, client_len);
        }
    }
    return NULL;
}

int main() {
    pthread_t udp_thread;
    pthread_create(&udp_thread, NULL, handle_udp_status, NULL);
    
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(TCP_PORT);
    
    bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr));
    listen(server_socket, 5);
    
    printf("Server listening on TCP 8080 and UDP 8081\n");
    
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &client_len);
        
        printf("Client connected: %s:%d\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
        
        pthread_mutex_lock(&clients_mutex);
        connected_clients++;
        pthread_mutex_unlock(&clients_mutex);
        
        int* new_sock = malloc(sizeof(int));
        *new_sock = client_socket;
        
        pthread_t client_thread;
        pthread_create(&client_thread, NULL, handle_tcp_client, (void*)new_sock);
        pthread_detach(client_thread);
    }
    return 0;
}

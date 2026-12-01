#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h> // system calls
#include <arpa/inet.h> // network sockets

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in server_addr;
    
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);
    
    connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
    // three way handshake SYN, ACK 
    
    char host[100], type[20], buffer[256];
    
    while (1) {
        printf("Enter domain: ");
        scanf("%s", host);
        if (strcmp(host, "EXIT") == 0) {
            write(sock, "EXIT", 4);
            break;
        }
        printf("Enter type: ");
        scanf("%s", type);
        
        sprintf(buffer, "%s %s", host, type);
        write(sock, buffer, strlen(buffer));
        
        memset(buffer, 0, sizeof(buffer));
        read(sock, buffer, sizeof(buffer)-1);
        printf("Server response:\n%s\n\n", buffer);
    }
    
    close(sock);
    return 0;
}

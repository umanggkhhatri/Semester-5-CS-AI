#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h> 
#include <arpa/inet.h>

int main() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in server_addr;
    
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8081);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);
    
    char* msg = "STATUS";
    sendto(sock, msg, strlen(msg), 0, (const struct sockaddr*)&server_addr, sizeof(server_addr));
    
    char buffer[256] = {0};
    socklen_t len = sizeof(server_addr);
    recvfrom(sock, buffer, sizeof(buffer)-1, 0, (struct sockaddr*)&server_addr, &len);
    
    printf("Server response:\n%s\n", buffer);
    
    close(sock);
    return 0;
}

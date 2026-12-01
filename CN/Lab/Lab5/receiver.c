#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

typedef struct {
    int seq_num;
    char data[256];
} Packet;

typedef struct {
    char ack_label[4];
    int seq_num;
} AckPacket;

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <Port>\n", argv[0]);
        exit(1);
    }

    int port = atoi(argv[1]);
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);

    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(1);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(sockfd, (const struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        exit(1);
    }

    printf("Receiver listening on port %d...\n\n", port);

    int expected_seq = 0;
    int ack_count = 0;
    Packet pkt;
    AckPacket ack_pkt;

    while (1) {
        int n = recvfrom(sockfd, &pkt, sizeof(pkt), 0, (struct sockaddr *)&client_addr, &addr_len);
        if (n > 0) {
            printf("[+] Received packet with Sequence Number: %d\n", pkt.seq_num);

            if (pkt.seq_num == expected_seq) {
                printf("    -> Delivered Message: %s\n", pkt.data);
                expected_seq = 1 - expected_seq; 
            } else {
                printf("    -> Duplicate packet detected! Sequence Number: %d. (Data dropped)\n", pkt.seq_num);
            }

            strcpy(ack_pkt.ack_label, "ACK");
            ack_pkt.seq_num = pkt.seq_num;
            ack_count++;

            if (ack_count % 5 == 0) {
                printf("    -> [SIMULATION] Dropping ACK | %d to simulate network loss...\n\n", ack_pkt.seq_num);
                continue; 
            }

            sendto(sockfd, &ack_pkt, sizeof(ack_pkt), 0, (const struct sockaddr *)&client_addr, addr_len);
            printf("    -> Sent: %s | %d\n\n", ack_pkt.ack_label, ack_pkt.seq_num);
        }
    }

    close(sockfd);
    return 0;
}

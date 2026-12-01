#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>

typedef struct {
    int seq_num;
    char data[256];
} Packet;

typedef struct {
    char ack_label[4];
    int seq_num;
} AckPacket;

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Usage: %s <Receiver IP> <Receiver Port>\n", argv[0]);
        exit(1);
    }

    char *ip = argv[1];
    int port = atoi(argv[2]);

    int sockfd;
    struct sockaddr_in server_addr;

    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(1);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = inet_addr(ip);

    struct timeval tv;
    tv.tv_sec = 5;
    tv.tv_usec = 0;
    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0) {
        perror("Setting timeout failed");
        exit(1);
    }

    int num_msgs;
    printf("Enter the number of messages to transmit: ");
    if (scanf("%d", &num_msgs) != 1) {
        printf("Invalid input.\n");
        exit(1);
    }

    int c;
    while ((c = getchar()) != '\n' && c != EOF);

    int current_seq = 0;
    Packet pkt;
    AckPacket ack_pkt;
    socklen_t addr_len = sizeof(server_addr);

    for (int i = 0; i < num_msgs; i++) {
        printf("\nEnter message %d: ", i + 1);
        char msg[256];
        if (fgets(msg, sizeof(msg), stdin) != NULL) {
            msg[strcspn(msg, "\n")] = 0; 
        }

        pkt.seq_num = current_seq;
        strcpy(pkt.data, msg);

        int ack_received = 0;
        
        while (!ack_received) {
            sendto(sockfd, &pkt, sizeof(pkt), 0, (const struct sockaddr *)&server_addr, sizeof(server_addr));
            
            printf("[+] Packet sequence number transmitted: %d\n", pkt.seq_num);

            int n = recvfrom(sockfd, &ack_pkt, sizeof(ack_pkt), 0, (struct sockaddr *)&server_addr, &addr_len);

            if (n < 0) {
                printf("    -> [TIMEOUT EVENT] 5 seconds passed without ACK!\n");
                printf("    -> [RETRANSMITTING] Retransmitting packet %d...\n", pkt.seq_num);
            } else {
                if (strcmp(ack_pkt.ack_label, "ACK") == 0 && ack_pkt.seq_num == current_seq) {
                    printf("    -> ACK received: %s | %d\n", ack_pkt.ack_label, ack_pkt.seq_num);
                    ack_received = 1;
                    current_seq = 1 - current_seq; 
                } else {
                    printf("    -> Invalid ACK received. Waiting...\n");
                }
            }
        }
    }

    printf("\nAll messages successfully transmitted in the correct order.\n");
    close(sockfd);
    return 0;
}

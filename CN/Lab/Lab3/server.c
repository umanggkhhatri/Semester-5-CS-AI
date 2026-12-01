#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define BUFFER_SIZE 4096

static int recv_all(int sockfd, char *buf, int len) {
  int total = 0;
  while (total < len) {
    int r = recv(sockfd, buf + total, len - total, 0);
    if (r <= 0)
      return r;
    total += r;
  }
  return total;
}

static int send_all(int sockfd, const char *buf, int len) {
  int total = 0;
  while (total < len) {
    int s = send(sockfd, buf + total, len - total, 0);
    if (s < 0)
      return -1;
    total += s;
  }
  return total;
}

static void handle_client(int client_fd, struct sockaddr_in *client_addr) {
  char client_ip[INET_ADDRSTRLEN];
  inet_ntop(AF_INET, &client_addr->sin_addr, client_ip, INET_ADDRSTRLEN);
  int client_port = ntohs(client_addr->sin_port);

  printf("\n[+] Client connected: %s:%d\n", client_ip, client_port);

  int n_net;
  if (recv_all(client_fd, (char *)&n_net, sizeof(n_net)) <= 0) {
    printf("[-] Failed to receive N from client.\n");
    return;
  }
  int N = ntohl(n_net);
  printf("    Receiving %d integer(s)...\n", N);

  if (N <= 0) {
    printf("[-] Invalid N=%d. Closing connection.\n", N);
    return;
  }

  int *arr = malloc(N * sizeof(int));
  if (!arr) {
    perror("malloc");
    return;
  }

  printf("    Integers received:");
  for (int i = 0; i < N; i++) {
    int val_net;
    if (recv_all(client_fd, (char *)&val_net, sizeof(val_net)) <= 0) {
      printf("\n[-] Connection lost while receiving integers.\n");
      free(arr);
      return;
    }
    arr[i] = ntohl(val_net);
    printf(" %d", arr[i]);
  }
  printf("\n");

  long long sum = 0;
  int min_val = arr[0], max_val = arr[0];
  for (int i = 0; i < N; i++) {
    sum += arr[i];
    if (arr[i] < min_val)
      min_val = arr[i];
    if (arr[i] > max_val)
      max_val = arr[i];
  }
  double avg = (double)sum / N;

  printf("    Minimum = %d\n", min_val);
  printf("    Maximum = %d\n", max_val);
  printf("    Sum     = %lld\n", sum);
  printf("    Average = %.2f\n", avg);

  free(arr);

  char result[BUFFER_SIZE];
  int len = snprintf(result, sizeof(result),
                     "Minimum = %d\n"
                     "Maximum = %d\n"
                     "Sum     = %lld\n"
                     "Average = %.2f\n",
                     min_val, max_val, sum, avg);

  int len_net = htonl(len);
  send_all(client_fd, (char *)&len_net, sizeof(len_net));
  send_all(client_fd, result, len);

  printf("[+] Results sent to client.\n");
}

int main(int argc, char *argv[]) {
  if (argc != 2) {
    fprintf(stderr, "Usage: %s <port>\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  int port = atoi(argv[1]);
  if (port <= 0 || port > 65535) {
    fprintf(stderr, "Invalid port: %s\n", argv[1]);
    exit(EXIT_FAILURE);
  }

  int server_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (server_fd < 0) {
    perror("socket");
    exit(EXIT_FAILURE);
  }

  int opt = 1;
  setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  struct sockaddr_in server_addr = {0};
  server_addr.sin_family = AF_INET;
  server_addr.sin_addr.s_addr = INADDR_ANY;
  server_addr.sin_port = htons(port);

  if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) <
      0) {
    perror("bind");
    close(server_fd);
    exit(EXIT_FAILURE);
  }

  if (listen(server_fd, 5) < 0) {
    perror("listen");
    close(server_fd);
    exit(EXIT_FAILURE);
  }

  printf("=== Integer Statistics Server ===\n");
  printf("Listening on port %d ...\n", port);
  printf("Press Ctrl+C to stop.\n\n");

  while (1) {
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);

    int client_fd =
        accept(server_fd, (struct sockaddr *)&client_addr, &addr_len);
    if (client_fd < 0) {
      perror("accept");
      continue;
    }

    handle_client(client_fd, &client_addr);

    close(client_fd);

    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);
    printf("[+] Client %s:%d disconnected.\n\n", client_ip,
           ntohs(client_addr.sin_port));
  }

  close(server_fd);
  return 0;
}

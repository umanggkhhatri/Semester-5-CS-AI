#include <arpa/inet.h>
#include <netdb.h>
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

  char hostname[256];
  if (gethostname(hostname, sizeof(hostname)) < 0) {
    perror("gethostname");
    exit(EXIT_FAILURE);
  }

  struct addrinfo hints = {0}, *res = NULL;
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;

  int gai_err = getaddrinfo(hostname, NULL, &hints, &res);
  if (gai_err != 0) {
    fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(gai_err));
    exit(EXIT_FAILURE);
  }

  struct sockaddr_in *resolved = (struct sockaddr_in *)res->ai_addr;
  char server_ip[INET_ADDRSTRLEN];
  inet_ntop(AF_INET, &resolved->sin_addr, server_ip, sizeof(server_ip));
  freeaddrinfo(res);

  printf("Local machine IP : %s\n", server_ip);
  printf("Connecting to    : %s:%d\n", server_ip, port);

  int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (sock_fd < 0) {
    perror("socket");
    exit(EXIT_FAILURE);
  }

  struct sockaddr_in server_addr = {0};
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = htons(port);
  inet_pton(AF_INET, server_ip, &server_addr.sin_addr);

  if (connect(sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) <
      0) {
    perror("connect");
    close(sock_fd);
    exit(EXIT_FAILURE);
  }

  printf("Connected to server.\n\n");

  int N;
  printf("Enter number of integers (N): ");
  if (scanf("%d", &N) != 1 || N <= 0) {
    fprintf(stderr, "Invalid value for N.\n");
    close(sock_fd);
    exit(EXIT_FAILURE);
  }

  int n_net = htonl(N);
  send_all(sock_fd, (char *)&n_net, sizeof(n_net));

  printf("Enter %d integer(s): ", N);
  for (int i = 0; i < N; i++) {
    int val;
    if (scanf("%d", &val) != 1) {
      fprintf(stderr, "Invalid integer input.\n");
      close(sock_fd);
      exit(EXIT_FAILURE);
    }
    int val_net = htonl(val);
    send_all(sock_fd, (char *)&val_net, sizeof(val_net));
  }

  int len_net;
  if (recv_all(sock_fd, (char *)&len_net, sizeof(len_net)) <= 0) {
    fprintf(stderr, "Failed to receive result length from server.\n");
    close(sock_fd);
    exit(EXIT_FAILURE);
  }
  int result_len = ntohl(len_net);

  if (result_len <= 0 || result_len >= BUFFER_SIZE) {
    fprintf(stderr, "Invalid result length: %d\n", result_len);
    close(sock_fd);
    exit(EXIT_FAILURE);
  }

  char result[BUFFER_SIZE];
  if (recv_all(sock_fd, result, result_len) <= 0) {
    fprintf(stderr, "Failed to receive result from server.\n");
    close(sock_fd);
    exit(EXIT_FAILURE);
  }
  result[result_len] = '\0';

  printf("\nResults from server:\n");
  printf("%s", result);

  close(sock_fd);
  return 0;
}

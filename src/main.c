#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <unistd.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>

#include <pthread.h>

#include "main.h"

// global lock
pthread_mutex_t db_mutex = PTHREAD_MUTEX_INITIALIZER;

#define PORT 12345

// set up TCP socket
int startConnection(char* addr, int port) {

  int server_fd = socket(AF_INET, SOCK_STREAM, 0);
  struct sockaddr_in address;
  address.sin_family = AF_INET;
  address.sin_port = htons(port);
  address.sin_addr.s_addr = inet_addr(addr);

  bind(server_fd, (struct sockaddr*)&address, sizeof(address));
  listen(server_fd, 3);

  printf("Server running on port %d\n", port);

  return server_fd;
}

void* handle_client(void* arg) {

  ClientArgs* args = (ClientArgs*) arg;

  int client_fd = args->client_fd;
  TableDA* tableDA = args->tableDA;

  bool isContinue = true;

  while (isContinue) {

    char* input = getTCPInput(client_fd);
  
    if (!input) {
      printf("Failed to get input\n");
      break;
    }

    // make it so a only one thread can interact with the DB at a time
    // not as efficient as using pthread_rwlock_wrlock(&db_lock) or pthread_rwlock_rdlock(&db_lock) depending on read/write, but good enough
    pthread_mutex_lock(&db_mutex);

    char* response = run(tableDA, input, "purpleSQL");

    pthread_mutex_unlock(&db_mutex);

    if (response != NULL) {
      ssize_t n = send(client_fd, response, strlen(response), 0);
      if (n < 0) perror("send failed");
    } else {
      printf("Unable to send response\n");
    }

    free(input);
    free(response);
  }
}


int main() {

  TableDA* tableDA = loadDatabase("purpleSQL");

  int server_fd = startConnection("127.0.0.1", 12345);
  
  while (true) {

    int client_fd = accept(server_fd, NULL, NULL);

    if (client_fd < 0) {
      printf("accept connection failed");
      continue;
    }

    printf("Accepted new connection: %dw\n", client_fd);

    ClientArgs* args = malloc(sizeof(ClientArgs));
    args->client_fd = client_fd;
    args->tableDA = tableDA;

    pthread_t tid;

    // handle_client is recv which will block. It will return here when the socket closes
    // can only pass args to handle_client bundled into a struct
    pthread_create(&tid, NULL, handle_client, args);

    pthread_detach(tid);

  }

  close(server_fd);
  

  free_TableDA(tableDA);

  return 0;
}
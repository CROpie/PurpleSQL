#ifndef REPL_H
#define REPL_H

#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>

#define MAX_USER_INPUT 1024

char* getTCPInput(int fd);

#endif

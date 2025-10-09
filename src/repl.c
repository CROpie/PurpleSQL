#include "repl.h"

char* getTCPInput(int fd) {
	static char buffer[MAX_USER_INPUT];
	int bytes_read = recv(fd, buffer, sizeof(buffer) - 1, 0);
	if (bytes_read <= 0) return NULL;

	buffer[bytes_read] = '\0';

	char* newline = strchr(buffer, '\n');
	if (newline) *newline = '\0';

	return strdup(buffer);
}
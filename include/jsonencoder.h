#ifndef JSONENCODER_H
#define JSONENCODER_H

#include "dbstruct.h"

#define MAX_JSON_OUTPUT 1024

char* encodeSelectionToJSON(SelectResponse* selectResponse);
char* messageResponse(char* message, char* string, double elapsed);
char* dataResponse(char* message, char* data, double elapsed);

#endif
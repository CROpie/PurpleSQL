#ifndef JSONENCODER_H
#define JSONENCODER_H

#include "dbstruct.h"

// able to handle 100,000 rows
// will move to dynamic eventually
#define MAX_JSON_OUTPUT 8388608

char* encodeSelectionToJSON(SelectResponse* selectResponse);
char* messageResponse(char* message, char* string, double elapsed);
char* dataResponse(char* message, char* data, double elapsed);

#endif
#ifndef JSONENCODER_H
#define JSONENCODER_H

#include "dbstruct.h"

#define MAX_JSON_OUTPUT 1024

char* encodeSelectionToJSON(SelectResponse* selectResponse);

#endif
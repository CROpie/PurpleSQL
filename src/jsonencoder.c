#include "jsonencoder.h"


/*
response = {
    data: [],
    message: ''    
}

*/

char* dataResponse(char* message, char* data, double elapsed) {
    char* buffer = calloc(MAX_JSON_OUTPUT, 1);
    snprintf(buffer, MAX_JSON_OUTPUT, "{\"message\":\"%s in %.4f ms\",\"data\":%s}", message, elapsed, data);
    return buffer;
}

char* messageResponse(char* message, char* string, double elapsed) {
    char* buffer = calloc(MAX_JSON_OUTPUT, 1);

    if (string) {
        // include error message
        snprintf(buffer, MAX_JSON_OUTPUT, "{\"message\":\"%s: %s (%.4f ms)\"}", message, string, elapsed);
    } else {
        snprintf(buffer, MAX_JSON_OUTPUT, "{\"message\":\"%s in %.4f ms\"}", message, elapsed);
    }
    return buffer;
}

// rowDA is rows from DB
// colDA is cols from select cmd
char* encodeSelectionToJSON(SelectResponse* selectResponse) {

    RowDA* rowDA = selectResponse->rowDA;
    ColDA* colDA = selectResponse->colDA;

    char* buffer = calloc(MAX_JSON_OUTPUT, 1);

    strcat(buffer, "[");

    for (int i = 0; i < rowDA->count; i++) {

        strcat(buffer, "{");

        for (int j = 0; j < colDA->count; j++) {

            char key[MAX_COL_NAME];
            sprintf(key, "\"%s\":", colDA->cols[j]->name);
            strcat(buffer, key);

            char value[128];
            switch (colDA->cols[j]->type) {
                case TYPE_INT:
                    sprintf(value, "%d", rowDA->rows[i]->valueDA->values[j]->as.intV);
                    break;
                case TYPE_BOOL:
                    if (rowDA->rows[i]->valueDA->values[j]->as.boolV) {
                        sprintf(value, "%d", 1);
                    } else {
                        sprintf(value, "%d", 0);
                    }
                    break;
                case TYPE_VARCHAR:
                    sprintf(value, "\"%s\"", rowDA->rows[i]->valueDA->values[j]->as.strV);
                    break;
                default:
                    printf("Unrecognized column type...\n");
            }
            strcat(buffer, value);
            if (j + 1 != colDA->count) {
                strcat(buffer, ",");
            }
        }

        if (i + 1 == rowDA->count) {
            strcat(buffer, "}");
        } else {
            strcat(buffer, "},");
        }
    }
    strcat(buffer, "]");
    return buffer;
}
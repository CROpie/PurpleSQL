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

#include "controller.h"

char* run(TableDA* tableDA, char* input, char* dbName) {

    TokenArray* tokenArray = tokenize(input);
    Command* command = parseTokenizedSql(tokenArray);

    char* response = NULL;

    switch (command->type) {

      case CMD_CREATE:
         Table* newTable = createTable(tableDA, command);
        if (command->type == CMD_ERROR) {
          response = messageResponse("Failed to create table", command->errMsg);
        } else {
          push_TableDA(tableDA, newTable);
          saveTableMetadata(newTable);
          saveDatabaseMetadata(tableDA, dbName);
          response = messageResponse("Table creation successful", NULL);
        }
        break;

      case CMD_INSERT:
        if (insertRecord(tableDA, command)) {
          Table* table = findTable(tableDA, command->tableName);
          saveTableMetadata(table);
          saveDatabaseMetadata(tableDA, dbName);
          response = messageResponse("Record insertion successful", NULL);
        } else {
          response = messageResponse("Failed to insert row", command->errMsg);
        }
        break;

      case CMD_SELECT:
        SelectResponse* selectResponse = selectRecords(tableDA, command); 

        if (command->type == CMD_ERROR || !selectResponse) {
          response = messageResponse("Failed to retrieve data", command->errMsg);

        } else {
          char* data = encodeSelectionToJSON(selectResponse);
          response = dataResponse("Data retrieved successfully", data);
          free(selectResponse);
        }
        break;

      case CMD_DROP:
        if (dropTable(tableDA, command)) {
          saveDatabaseMetadata(tableDA, dbName);
          response = messageResponse("Table deleted successfully", NULL);
        } else {
          response = messageResponse("Failed to drop table", command->errMsg);

        }
        break;

      // case CMD_EXIT:
      //   response = "{\"data\":\"goodbyte\"}";
      //   printf("goodbyte\n");
      //   isContinue = false;
      //   break;
        
      case CMD_UNDEFINED:
      default:

        response = messageResponse("Unrecognized command", NULL);
    }

  printf("response: %s\n", response);
  free_Command(command);
  freeTokenArray(tokenArray);
  return response;
}
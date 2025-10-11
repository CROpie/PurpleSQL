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
          // response = strdup("{\"data\":\"Failed to create table\"}");
          // printf("Failed to create table: %s\n", command->errMsg);
        } else {
          push_TableDA(tableDA, newTable);
          // response = strdup("{\"data\":\"Table creation successful\"}");
          // printf("Table creation successful.\n");
          saveTableMetadata(newTable);
          saveDatabaseMetadata(tableDA, dbName);
          response = messageResponse("Table creation successful", NULL);
        }
        break;

      case CMD_INSERT:
        if (insertRecord(tableDA, command)) {
          // response = strdup("{\"data\":\"Record insertion successful\"}");
          // printf("Record insertion successful.\n");
          Table* table = findTable(tableDA, command->tableName);
          saveTableMetadata(table);
          saveDatabaseMetadata(tableDA, dbName);
          response = messageResponse("Record insertion successful", NULL);
        } else {
          // response = strdup("{\"data\":\"Failed to insert row.\"}");
          // printf("Failed to insert row. %s\n", command->errMsg);
          response = messageResponse("Failed to insert row", command->errMsg);
        }
        break;

      case CMD_SELECT:
        SelectResponse* selectResponse = selectRecords(tableDA, command); 

        if (command->type == CMD_ERROR || !selectResponse) {
          // response = strdup("{\"data\":\"Failed to retrieve data.\"}");
          // printf("Failed to retrieve data. %s\n", command->errMsg);
          response = messageResponse("Failed to retrieve data", command->errMsg);

        } else {
          // response = "{\"data\":\"Got data.\"}";
          char* data = encodeSelectionToJSON(selectResponse);
          response = dataResponse("Data retrieved successfully", data);
        //  response = encodeSelectionToJSON(selectResponse);

          free(selectResponse);
          // response = strdup(selection->encodedString);
          // send(client_fd, selection->encodedString, strlen(selection->encodedString), 0);
        }
        break;

      case CMD_DROP:
        if (dropTable(tableDA, command)) {
          // response = strdup("{\"data\":\"Table deleted successfully\"}");
          // printf("Table deleted.\n");
          saveDatabaseMetadata(tableDA, dbName);
          response = messageResponse("Table deleted successfully", NULL);
        } else {
          // response = strdup("{\"data\":\"Failed to drop table.\"}");
          // printf("%s\n", command->errMsg);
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
        // printf("Unrecognized command\n");
        // response = strdup("{\"data\":\"Unrecognized command\"}\n");
        response = messageResponse("Unrecognized command", NULL);
    }

  // freeCommand(command);

  // this will free the malloc'd args in main
  // free(args);
  printf("response: %s\n", response);
  free(command);
  freeTokenArray(tokenArray);
  return response;
}
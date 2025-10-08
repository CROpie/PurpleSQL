#ifndef PARSER_H
#define PARSER_H

#include "dbstruct.h"
#include "tokenizer.h"
#include "string.h"

Command* parseTokenizedSql(TokenArray* arr);

void createTableAlgo(TokenArray* arr, Command* command);
void insertIntoAlgo(TokenArray* arr, Command* command);
void selectWhereAlgo(TokenArray* arr, Command* command);
void dropTableAlgo(TokenArray* arr, Command* command);

#endif

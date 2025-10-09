#ifndef DATABASE_H
#define DATABASE_H

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "dbstruct.h"
#include "persister.h"

Table* createTable(TableDA* tables, Command* command);
bool insertRecord(TableDA* tableDA, Command* command);
SelectResponse* selectRecords(TableDA* tableDA, Command* command);
TableDA* dropTable(TableDA* tableDA, Command* command);

void serializeRowToPage(Table* table, Page* page, Row* row);
Row* deserializeRowFromPage(Table* table, int rowIndex);

#endif
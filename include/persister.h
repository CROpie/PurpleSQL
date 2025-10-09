#ifndef PERSISTER_H
#define PERSISTER_H

#include <sys/stat.h> // mkdir
#include <unistd.h> // rmdir
#include <sys/types.h>
#include <errno.h>

#include "dbstruct.h"
#include "database.h"

#define DB_DIR "data"
#define MAX_DIR 64
#define MAX_PATH 128

void saveTableMetadata(Table* table);
Table* loadTableMetadata(char* tableName);
int deleteTableFiles(char* tableName);

void savePage(Page* page, char* tableName, int pageNum);
Page* loadPage(char* tableName, int pageNum);

void saveDatabaseMetadata(TableDA* tableDA, char* dbName);
TableDA* loadDatabase(char* dbName);

#endif
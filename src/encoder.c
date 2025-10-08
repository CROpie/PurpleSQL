#include "encoder.h"

void ensureDirExists(char* dirName) {
    struct stat st = {0};

    if (stat(dirName, &st) == -1) {
        if (mkdir(dirName, 0755) != 0) {
            printf("Failed to create directory '%s': %s\n", dirName, strerror(errno));
            exit(EXIT_FAILURE);
        }
    }
}

FILE* startRead(char* tableName, char* ext) {
    char dir[MAX_DIR];
    snprintf(dir, sizeof(dir), DB_DIR "/%s", tableName);
    ensureDirExists(dir);

    char path[MAX_PATH];
    snprintf(path, sizeof(path), "%s/%s.%s", dir, tableName, ext);

    FILE* fp = fopen(path, "rb+");

    if (!fp) {
        fp = fopen(path, "wb+");
        if (!fp) {
            printf("Unable to open file.\n");
            exit(EXIT_FAILURE);
        }
    }
}

FILE* startWrite(char* tableName, char* ext) {
    ensureDirExists("data");

    char dir[MAX_DIR];
    snprintf(dir, sizeof(dir), DB_DIR "/%s", tableName);
    ensureDirExists(dir);

    char path[MAX_PATH];
    snprintf(path, sizeof(path), "%s/%s.%s", dir, tableName, ext);

    FILE* fp = fopen(path, "rb+");

    if (!fp) {
        fp = fopen(path, "wb+");
        if (!fp) {
            printf("Unable to open file.\n");
            exit(EXIT_FAILURE);
        }
    }
    return fp;
}

Table* loadTableMetadata(char* tableName) {

    FILE* fp = startRead(tableName, "meta");

    Table* table = calloc(sizeof(Table), 1);
    table->name = calloc(sizeof(strlen(tableName)), 1);
    strcpy(table->name, tableName);

    fread(&table->rowCount, sizeof(int), 1, fp);
    table->pageDA = calloc(1, sizeof(PageDA));
    fread(&table->pageDA->count, sizeof(int), 1, fp);
    fread(&table->pageDA->capacity, sizeof(int), 1, fp);
    table->pageDA->pages = calloc(table->pageDA->capacity, sizeof(Page*));
    fread(&table->schema.colCount, sizeof(int), 1, fp);
    fread(&table->schema.rowSize, sizeof(int), 1, fp);
    fread(&table->schema.rowsPerPage, sizeof(int), 1, fp);
    table->schema.colDefs = calloc(table->schema.colCount, sizeof(ColDef));
    for (int i = 0; i < table->schema.colCount; i++) {
        fread(&table->schema.colDefs[i], sizeof(ColDef), 1, fp);
    }

    fclose(fp);
    return table;
}

void saveTableMetadata(Table* table) {
    FILE* fp = startWrite(table->name, "meta");

    fwrite(&table->rowCount, sizeof(int), 1, fp);
    fwrite(&table->pageDA->count, sizeof(int), 1, fp);
    fwrite(&table->pageDA->capacity, sizeof(int), 1, fp);
    fwrite(&table->schema.colCount, sizeof(int), 1, fp);
    fwrite(&table->schema.rowSize, sizeof(int), 1, fp);
    fwrite(&table->schema.rowsPerPage, sizeof(int), 1, fp);
    for (int i = 0; i < table->schema.colCount; i++) {
        fwrite(&table->schema.colDefs[i], sizeof(ColDef), 1, fp);
    }
    fclose(fp);
}

Page* loadPage(char* tableName, int pageNum) {

    FILE* fp = startRead(tableName, "db");

    Page* page = calloc(sizeof(Page), 1);

    long offset = pageNum * sizeof(Page);
    fseek(fp, offset, SEEK_SET);

    fread(page, sizeof(Page), 1, fp);
    fclose(fp);

    return page;
}

void savePage(Page* page, char* tableName, int pageNum) {

    FILE* fp = startWrite(tableName, "db");

    long offset = pageNum * sizeof(Page);
    fseek(fp, offset, SEEK_SET);

    fwrite(page, sizeof(Page), 1, fp);
    fclose(fp);
}

int deleteTableFiles(char* tableName) {
  char dir[MAX_DIR];
  snprintf(dir, sizeof(dir), DB_DIR "/%s", tableName);

  char metaPath[MAX_PATH];
  snprintf(metaPath, sizeof(metaPath), "%s/%s.meta", dir, tableName);

  char dataPath[MAX_PATH];
  snprintf(dataPath, sizeof(dataPath), "%s/%s.db", dir, tableName);

  if (remove(metaPath) != 0) return -1;

  if (remove(dataPath) != 0) return -2;
  
  if (rmdir(dir) != 0) return -3;

  return 0;
}
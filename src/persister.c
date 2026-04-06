#include "persister.h"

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
    return fp;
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

    Table* table = calloc(1, sizeof(Table));
    table->name = strdup(tableName);
    table->pageDA = calloc(1, sizeof(PageDA));
    table->schema.colDA = calloc(1, sizeof(ColDA));

    ColDA* schemaColDA = table->schema.colDA; // shorthand

    strcpy(table->name, tableName);

    fread(&table->rowCount, sizeof(int), 1, fp);
    fread(&table->autoIncValue, sizeof(int), 1, fp);

    fread(&table->pageDA->count, sizeof(int), 1, fp);
    fread(&table->pageDA->capacity, sizeof(int), 1, fp);
    table->pageDA->pages = calloc(table->pageDA->capacity, sizeof(Page*));

    fread(&table->schema.rowSize, sizeof(int), 1, fp);
    fread(&table->schema.rowsPerPage, sizeof(int), 1, fp);
    fread(&schemaColDA->count, sizeof(int), 1, fp);
    schemaColDA->cols = calloc(schemaColDA->capacity, sizeof(Col*));

    int colCount = schemaColDA->count;
    for (int i = 0; i < colCount; i++) {
        Col* col = calloc(1, sizeof(Col));
        col->name = calloc(MAX_COL_NAME, 1);
        col->tableName = NULL;
        fread(col->name, 1, MAX_COL_NAME, fp);
        fread(&col->type, sizeof(ColType), 1, fp);
        fread(&col->length, sizeof(int), 1, fp);
        fread(&col->attr, sizeof(bool), 8, fp);
        schemaColDA->cols[i] = col;
    }

    fclose(fp);
    return table;
}

void saveTableMetadata(Table* table) {
    FILE* fp = startWrite(table->name, "meta");

    ColDA* schemaColDA = table->schema.colDA;

    fwrite(&table->rowCount, sizeof(int), 1, fp);
    fwrite(&table->autoIncValue, sizeof(int), 1, fp);

    fwrite(&table->pageDA->count, sizeof(int), 1, fp);
    fwrite(&table->pageDA->capacity, sizeof(int), 1, fp);

    fwrite(&table->schema.rowSize, sizeof(int), 1, fp);
    fwrite(&table->schema.rowsPerPage, sizeof(int), 1, fp);

    fwrite(&schemaColDA->count, sizeof(int), 1, fp);



    for (int i = 0; i < schemaColDA->count; i++) {
        Col* col = schemaColDA->cols[i];
        fwrite(col->name, 1, MAX_COL_NAME, fp);
        fwrite(&col->type, sizeof(ColType), 1, fp);
        fwrite(&col->length, sizeof(int), 1, fp);
        fwrite(&col->attr, sizeof(bool), 8, fp);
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

void saveDatabaseMetadata(TableDA* tableDA, char* dbName) {
    FILE* fp = startWrite(dbName, "db");

    fwrite(&tableDA->count, sizeof(int), 1, fp);
    fwrite(&tableDA->capacity, sizeof(int), 1, fp);

    for (int i = 0; i < tableDA->count; i++) {
        char* paddedTableName = calloc(1, MAX_TABLE_NAME);
        strncpy(paddedTableName, tableDA->tables[i]->name, MAX_TABLE_NAME - 1);
        fwrite(paddedTableName, sizeof(char), MAX_TABLE_NAME, fp);
    }
    fclose(fp);
}

TableDA* loadDatabase(char* dbName) {
    FILE* fp = startRead(dbName, "db");

    int count;
    int capacity;

    if (!fread(&count, sizeof(int), 1, fp)) {
        count = 0;
    }
    if (!fread(&capacity, sizeof(int), 1, fp)) {
        capacity = 4;
    }

    TableDA* tableDA = init_TableDA(capacity);

    for (int i = 0; i < count; i++) {
        char tableName[MAX_TABLE_NAME];
        fread(&tableName, sizeof(char), MAX_TABLE_NAME, fp);
        Table* table = loadTableMetadata(tableName);
        push_TableDA(tableDA, table);
    }

    fclose(fp);

    return tableDA;
}
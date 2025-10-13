#include "./unity/src/unity.h"

#include <string.h>
#include <stdlib.h>

#include "persister.h"

void setUp(void) {}

void tearDown(void) {}

void test_remove_data(void) {
    remove("data/unitTestTable/unitTestTable.db");
    remove("data/unitTestTable/unitTestTable.meta");
    remove("data/unitTestDatabase/unitTestDatabase.db");
}

// Create in-memory table
// Save DB metadata
void test_save_database(void) {
    TableDA* tableDA = init_TableDA(1);
    saveDatabaseMetadata(tableDA, "unitTestDatabase");

    // assert file has been created
    FILE* fpDB = fopen("data/unitTestDatabase/unitTestDatabase.db", "r");
    TEST_ASSERT_NOT_NULL(fpDB);

    // assert number of tables in DB
    int tableCount;
    fread(&tableCount, sizeof(int), 1, fpDB);
    TEST_ASSERT_EQUAL_INT(0, tableCount);

    fclose(fpDB);
}

// Load DB metadata
// Save a table into DB
void test_save_table(void) {
    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = loadDatabase("unitTestDatabase");
    Table* table = make_Table("unitTestTable", 3, 1);
    push_TableDA(tableDA, table);
    
    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_AUTO_INCREMENT));
    push_ColDA(table->schema.colDA, make_Col("username", TYPE_VARCHAR, 64 + 1, COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("isAdmin", TYPE_BOOL, sizeof(bool), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int) + 65 + sizeof(bool);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    saveTableMetadata(table);
    saveDatabaseMetadata(tableDA, "unitTestDatabase");

    // assert table file has been created
    FILE* fpTable = fopen("data/unitTestTable/unitTestTable.meta", "r");
    TEST_ASSERT_NOT_NULL(fpTable);

    // assert number of rows in table
    int rowCount;
    fread(&rowCount, sizeof(int), 1, fpTable);
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, rowCount, "rowCount");

    int autoIncVal;
    fread(&autoIncVal, sizeof(int), 1, fpTable);
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, autoIncVal, "autoincrement value");

    int pageCount;
    fread(&pageCount, sizeof(int), 1, fpTable);
    TEST_ASSERT_EQUAL_INT(0, pageCount);

    int pageCapacity;
    fread(&pageCapacity, sizeof(int), 1, fpTable);
    TEST_ASSERT_EQUAL_INT(1, pageCapacity);

    int rowSize;
    fread(&rowSize, sizeof(int), 1, fpTable);
    TEST_ASSERT_EQUAL_INT(71, rowSize);
    
    int rowsPerPage;
    fread(&rowsPerPage, sizeof(int), 1, fpTable);
    TEST_ASSERT_EQUAL_INT(57, rowsPerPage);

    int schemaColCount;
    fread(&schemaColCount, sizeof(int), 1, fpTable);
    TEST_ASSERT_EQUAL_INT_MESSAGE(3, schemaColCount, "schemaColCount");

    // assert database file has been updated
    FILE* fpDB = fopen("data/unitTestDatabase/unitTestDatabase.db", "r");
    TEST_ASSERT_NOT_NULL(fpDB);

    // assert number of tables in DB
    int tableCount;
    fread(&tableCount, sizeof(int), 1, fpDB);
    TEST_ASSERT_EQUAL_INT(1, tableCount);

    fclose(fpTable);
    fclose(fpDB);
}

void test_load_table(void) {
    TableDA* tableDA = loadDatabase("unitTestDatabase");
    Table* table = findTable(tableDA, "unitTestTable");

    TEST_ASSERT_EQUAL_INT(0, table->rowCount);

    ColDA* colDA = table->schema.colDA;
    TEST_ASSERT_EQUAL_INT(3, colDA->count);
    TEST_ASSERT_EQUAL_STRING("id", colDA->cols[0]->name);
    TEST_ASSERT_EQUAL_INT(TYPE_INT, colDA->cols[0]->type);
    TEST_ASSERT_EQUAL_INT(true, colDA->cols[0]->attr[COL_AUTO_INCREMENT]);
    TEST_ASSERT_EQUAL_STRING("username", colDA->cols[1]->name);
    TEST_ASSERT_EQUAL_INT(TYPE_VARCHAR, colDA->cols[1]->type);
    TEST_ASSERT_EQUAL_STRING("isAdmin", colDA->cols[2]->name);
    TEST_ASSERT_EQUAL_INT(TYPE_BOOL, colDA->cols[2]->type);
}

// Load DB metadata
// -> includes load table metadata
// Create Row structs
// Serialize into Pages
// Save pages to DB
// Save updated table metadata to DB
void test_save_data(void) {
    TableDA* tableDA = loadDatabase("unitTestDatabase");
    Table* table = tableDA->tables[0];

    // Create a single row and direct insert into page
    ValueDA* valueDA = init_ValueDA(2);
    push_ValueDA(valueDA, make_IntValue(47));
    push_ValueDA(valueDA, make_Value("Chris"));
    push_ValueDA(valueDA, make_BoolValue(true));

    Row* row = make_Row(false, valueDA);

    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    table->pageDA->count++;
    serializeRowToPage(table, table->pageDA->pages[0], row);
    table->rowCount++;

    saveTableMetadata(table);
    savePage(table->pageDA->pages[0], table->name, 0);

    // assert table file has been updated
    FILE* fpTable = fopen("data/unitTestTable/unitTestTable.meta", "r");
    TEST_ASSERT_NOT_NULL(fpTable);

    int rowCount;
    fread(&rowCount, sizeof(int), 1, fpTable);
    TEST_ASSERT_EQUAL_INT_MESSAGE(1, rowCount, "rowCount");

    int autoIncVal;
    fread(&autoIncVal, sizeof(int), 1, fpTable);
    // doesn't make sense to check this, it is modified in a function that isn't going to run
    // TEST_ASSERT_EQUAL_INT_MESSAGE(1, autoIncVal, "autoincrement value");

    int pageCount;
    fread(&pageCount, sizeof(int), 1, fpTable);
    TEST_ASSERT_EQUAL_INT(1, pageCount);

    FILE* fpData = fopen("data/unitTestTable/unitTestTable.db", "r");
    TEST_ASSERT_NOT_NULL(fpData);

    bool isDeleted;
    fread(&isDeleted, sizeof(bool), 1, fpData);
    TEST_ASSERT_EQUAL_INT_MESSAGE(false, isDeleted, "isDeleted");

    int id;
    fread(&id, sizeof(int), 1, fpData);
    TEST_ASSERT_EQUAL_INT_MESSAGE(47, id, "id");

    char* username = calloc(1, 64 + 1);
    fread(username, 64 + 1, 1, fpData);
    username[64 + 1] = '\0';
    TEST_ASSERT_EQUAL_STRING_MESSAGE("Chris", username, "username");

    bool isAdmin;
    fread(&isAdmin, sizeof(bool), 1, fpData);
    TEST_ASSERT_EQUAL_INT_MESSAGE(true, isAdmin, "isAdmin");

    fclose(fpTable);
    fclose(fpData);
}

// Load table metadata from DB
// Load page data from DB
// Deserialize page into rows
void test_load_data(void) {
    TableDA* tableDA = loadDatabase("unitTestDatabase");
    Table* table = tableDA->tables[0];

    // loadPage runs inside this function
    Row* extractedRow = deserializeRowFromPage(table, 0);

    TEST_ASSERT_EQUAL_INT(47, extractedRow->valueDA->values[0]->as.intV);
    TEST_ASSERT_EQUAL_STRING("Chris", extractedRow->valueDA->values[1]->as.strV);
    TEST_ASSERT_EQUAL_INT(true, extractedRow->valueDA->values[2]->as.boolV);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_remove_data);
    RUN_TEST(test_save_database);
    RUN_TEST(test_save_table);
    RUN_TEST(test_load_table);
    RUN_TEST(test_save_data);
    RUN_TEST(test_load_data);
}
#include "./unity/src/unity.h"

#include "string.h"
#include "stdlib.h"

#include "database.h"

void setUp(void) {}

void tearDown(void) {}

void pushColDef(TableSchema* schema, char* colName, ColType type) {
    size_t len = strlen(colName);
    strncpy(schema->colDefs[schema->colCount].name, colName, len);
    schema->colDefs[schema->colCount].name[len] = '\0';
    schema->colDefs[schema->colCount].type = type;
    schema->colCount++;
}

Command* makeInsertCommand(char* tableName) {
    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_INSERT;
    cmd->tableName = strdup(tableName);
    cmd->as.insert = calloc(1, sizeof(I_Cmd));
}

void test_insert_into_one_column_one_row(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = initTable_DA(4);
    Table* table = makeTable("myTable");
    pushTable_DA(tableDA, table);

    table->schema.colDefs = calloc(1, sizeof(ColDef));

    pushColDef(&table->schema, "id", TYPE_INT);

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cols
    cmd->as.insert->colDA = initI_Col_DA(4);
    pushI_Col_DA(cmd->as.insert->colDA, "id");

    // rows
    cmd->as.insert->rowsDA = initI_Rows_DA(4);
    I_Values_DA* valuesDA = initI_Values_DA(4);
    pushI_Values_DA(valuesDA, "47");

    I_Row row;
    row.valuesDA = valuesDA;
    pushI_Rows_DA(cmd->as.insert->rowsDA, row);

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(true, isSuccess);
    TEST_ASSERT_NOT_NULL(table->pageDA->pages[0]);

    TEST_ASSERT_EQUAL_INT(1, table->rowCount);

    Row* rowZero = deserializeRowFromPage(table, 0);

    TEST_ASSERT_EQUAL_INT(47, rowZero->values[0].as.intV);
}

void test_insert_into_three_columns_one_row(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = initTable_DA(4);
    Table* table = makeTable("myTable");
    pushTable_DA(tableDA, table);

    table->schema.colDefs = calloc(3, sizeof(ColDef));

    pushColDef(&table->schema, "id", TYPE_INT);
    pushColDef(&table->schema, "username", TYPE_VARCHAR);
    pushColDef(&table->schema, "isAdmin", TYPE_BOOL);

    table->schema.rowSize = sizeof(bool) + sizeof(int) + VARCHAR + sizeof(bool);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cols
    cmd->as.insert->colDA = initI_Col_DA(4);
    pushI_Col_DA(cmd->as.insert->colDA, "id");
    pushI_Col_DA(cmd->as.insert->colDA, "username");
    pushI_Col_DA(cmd->as.insert->colDA, "isAdmin");

    // rows
    cmd->as.insert->rowsDA = initI_Rows_DA(4);
    I_Values_DA* valuesDA = initI_Values_DA(4);
    pushI_Values_DA(valuesDA, "47");
    pushI_Values_DA(valuesDA, "chris");
    pushI_Values_DA(valuesDA, "true");

    I_Row row;
    row.valuesDA = valuesDA;
    pushI_Rows_DA(cmd->as.insert->rowsDA, row);

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(true, isSuccess);
    TEST_ASSERT_NOT_NULL(table->pageDA->pages[0]);

    TEST_ASSERT_EQUAL_INT(1, table->rowCount);

    int rowIndex = 0;

    Row* extractedRow = deserializeRowFromPage(table, rowIndex);

    TEST_ASSERT_EQUAL_INT(47, extractedRow->values[0].as.intV);
    TEST_ASSERT_EQUAL_STRING("chris", extractedRow->values[1].as.strV);
    TEST_ASSERT_EQUAL_INT(true, extractedRow->values[2].as.boolV);

}

void test_insert_into_three_columns_one_row_order_different_to_schema(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = initTable_DA(4);
    Table* table = makeTable("myTable");
    pushTable_DA(tableDA, table);

    table->schema.colDefs = calloc(3, sizeof(ColDef));

    pushColDef(&table->schema, "id", TYPE_INT);
    pushColDef(&table->schema, "username", TYPE_VARCHAR);
    pushColDef(&table->schema, "isAdmin", TYPE_BOOL);

    table->schema.rowSize = sizeof(bool) + sizeof(int) + VARCHAR + sizeof(bool);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cols
    cmd->as.insert->colDA = initI_Col_DA(4);
    pushI_Col_DA(cmd->as.insert->colDA, "username");
    pushI_Col_DA(cmd->as.insert->colDA, "isAdmin");
    pushI_Col_DA(cmd->as.insert->colDA, "id");

    // rows
    cmd->as.insert->rowsDA = initI_Rows_DA(4);
    I_Values_DA* valuesDA = initI_Values_DA(4);
    pushI_Values_DA(valuesDA, "chris");
    pushI_Values_DA(valuesDA, "true");
    pushI_Values_DA(valuesDA, "47");

    I_Row row;
    row.valuesDA = valuesDA;
    pushI_Rows_DA(cmd->as.insert->rowsDA, row);

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(true, isSuccess);
    TEST_ASSERT_NOT_NULL(table->pageDA->pages[0]);

    TEST_ASSERT_EQUAL_INT(1, table->rowCount);

    int rowIndex = 0;

    Row* extractedRow = deserializeRowFromPage(table, rowIndex);

    TEST_ASSERT_EQUAL_INT(47, extractedRow->values[0].as.intV);
    TEST_ASSERT_EQUAL_STRING("chris", extractedRow->values[1].as.strV);
    TEST_ASSERT_EQUAL_INT(true, extractedRow->values[2].as.boolV);

}

void test_insert_into_one_column_three_rows(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = initTable_DA(4);
    Table* table = makeTable("myTable");
    pushTable_DA(tableDA, table);

    table->schema.colDefs = calloc(1, sizeof(ColDef));

    pushColDef(&table->schema, "id", TYPE_INT);

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cols
    cmd->as.insert->colDA = initI_Col_DA(4);
    pushI_Col_DA(cmd->as.insert->colDA, "id");

    // rows
    cmd->as.insert->rowsDA = initI_Rows_DA(4);

    I_Row row0;
    I_Values_DA* valuesDA0 = initI_Values_DA(4);
    pushI_Values_DA(valuesDA0, "2");
    row0.valuesDA = valuesDA0;
    pushI_Rows_DA(cmd->as.insert->rowsDA, row0);

    I_Row row1;
    I_Values_DA* valuesDA1 = initI_Values_DA(4);
    pushI_Values_DA(valuesDA1, "4");
    row1.valuesDA = valuesDA1;
    pushI_Rows_DA(cmd->as.insert->rowsDA, row1);

    I_Row row2;
    I_Values_DA* valuesDA2 = initI_Values_DA(4);
    pushI_Values_DA(valuesDA2, "8");
    row2.valuesDA = valuesDA2;
    pushI_Rows_DA(cmd->as.insert->rowsDA, row2);

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(true, isSuccess);
    TEST_ASSERT_NOT_NULL(table->pageDA->pages[0]);

    TEST_ASSERT_EQUAL_INT(3, table->rowCount);

    Row* rowZero = deserializeRowFromPage(table, 0);
    Row* rowOne = deserializeRowFromPage(table, 1);
    Row* rowTwo = deserializeRowFromPage(table, 2);

    TEST_ASSERT_EQUAL_INT(2, rowZero->values[0].as.intV);
    TEST_ASSERT_EQUAL_INT(4, rowOne->values[0].as.intV);
    TEST_ASSERT_EQUAL_INT(8, rowTwo->values[0].as.intV);
}

void test_insert_into_table_not_found(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = initTable_DA(4);
    Table* table = makeTable("myTable");
    pushTable_DA(tableDA, table);

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myOtherTable");

    // cols
    cmd->as.insert->colDA = initI_Col_DA(4);
    pushI_Col_DA(cmd->as.insert->colDA, "id");

    // rows
    cmd->as.insert->rowsDA = initI_Rows_DA(4);
    I_Values_DA* valuesDA = initI_Values_DA(4);
    pushI_Values_DA(valuesDA, "47");

    I_Row row;
    row.valuesDA = valuesDA;
    pushI_Rows_DA(cmd->as.insert->rowsDA, row);

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("table not found", cmd->errMsg);
}

void test_insert_into_col_not_in_schema(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = initTable_DA(4);
    Table* table = makeTable("myTable");
    pushTable_DA(tableDA, table);

    table->schema.colDefs = calloc(1, sizeof(ColDef));

    pushColDef(&table->schema, "id", TYPE_INT);

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;


    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cols
    cmd->as.insert->colDA = initI_Col_DA(4);
    pushI_Col_DA(cmd->as.insert->colDA, "age");

    // rows
    cmd->as.insert->rowsDA = initI_Rows_DA(4);
    I_Values_DA* valuesDA = initI_Values_DA(4);
    pushI_Values_DA(valuesDA, "47");

    I_Row row;
    row.valuesDA = valuesDA;
    pushI_Rows_DA(cmd->as.insert->rowsDA, row);

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("unrecognized column entered", cmd->errMsg);
}

void test_insert_into_duplicate_col(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = initTable_DA(4);
    Table* table = makeTable("myTable");
    pushTable_DA(tableDA, table);

    table->schema.colDefs = calloc(1, sizeof(ColDef));

    pushColDef(&table->schema, "id", TYPE_INT);
    pushColDef(&table->schema, "age", TYPE_INT);

    table->schema.rowSize = sizeof(bool) + 2 * sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;


    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cols
    cmd->as.insert->colDA = initI_Col_DA(4);
    pushI_Col_DA(cmd->as.insert->colDA, "age");
    pushI_Col_DA(cmd->as.insert->colDA, "age");

    // rows
    cmd->as.insert->rowsDA = initI_Rows_DA(4);
    I_Values_DA* valuesDA = initI_Values_DA(4);
    pushI_Values_DA(valuesDA, "47");
    pushI_Values_DA(valuesDA, "101");

    I_Row row;
    row.valuesDA = valuesDA;
    pushI_Rows_DA(cmd->as.insert->rowsDA, row);

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("duplicate column entered", cmd->errMsg);
}

void test_insert_into_no_value_for_col(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = initTable_DA(4);
    Table* table = makeTable("myTable");
    pushTable_DA(tableDA, table);

    table->schema.colDefs = calloc(1, sizeof(ColDef));

    pushColDef(&table->schema, "id", TYPE_INT);
    pushColDef(&table->schema, "age", TYPE_INT);

    table->schema.rowSize = sizeof(bool) + 2 * sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;


    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cols
    cmd->as.insert->colDA = initI_Col_DA(4);
    pushI_Col_DA(cmd->as.insert->colDA, "id");
    pushI_Col_DA(cmd->as.insert->colDA, "age");

    // rows
    cmd->as.insert->rowsDA = initI_Rows_DA(4);
    I_Values_DA* valuesDA = initI_Values_DA(4);
    pushI_Values_DA(valuesDA, "47");

    I_Row row;
    row.valuesDA = valuesDA;
    pushI_Rows_DA(cmd->as.insert->rowsDA, row);

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("no value for a particular column", cmd->errMsg);
}

void test_insert_into_int_value_not_int(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = initTable_DA(4);
    Table* table = makeTable("myTable");
    pushTable_DA(tableDA, table);

    table->schema.colDefs = calloc(1, sizeof(ColDef));

    pushColDef(&table->schema, "id", TYPE_INT);

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;


    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cols
    cmd->as.insert->colDA = initI_Col_DA(4);
    pushI_Col_DA(cmd->as.insert->colDA, "id");

    // rows
    cmd->as.insert->rowsDA = initI_Rows_DA(4);
    I_Values_DA* valuesDA = initI_Values_DA(4);
    pushI_Values_DA(valuesDA, "fourty-seven");

    I_Row row;
    row.valuesDA = valuesDA;
    pushI_Rows_DA(cmd->as.insert->rowsDA, row);

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("int column has non-int value", cmd->errMsg);
}

void test_insert_into_bool_value_not_bool(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = initTable_DA(4);
    Table* table = makeTable("myTable");
    pushTable_DA(tableDA, table);

    table->schema.colDefs = calloc(1, sizeof(ColDef));

    pushColDef(&table->schema, "isAdmin", TYPE_BOOL);

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;


    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cols
    cmd->as.insert->colDA = initI_Col_DA(4);
    pushI_Col_DA(cmd->as.insert->colDA, "isAdmin");

    // rows
    cmd->as.insert->rowsDA = initI_Rows_DA(4);
    I_Values_DA* valuesDA = initI_Values_DA(4);
    pushI_Values_DA(valuesDA, "47");

    I_Row row;
    row.valuesDA = valuesDA;
    pushI_Rows_DA(cmd->as.insert->rowsDA, row);

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("bool column has non-bool value", cmd->errMsg);
}

void test_insert_into_string_value_too_long(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = initTable_DA(4);
    Table* table = makeTable("myTable");
    pushTable_DA(tableDA, table);

    table->schema.colDefs = calloc(1, sizeof(ColDef));

    pushColDef(&table->schema, "username", TYPE_VARCHAR);

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;


    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cols
    cmd->as.insert->colDA = initI_Col_DA(4);
    pushI_Col_DA(cmd->as.insert->colDA, "username");

    // rows
    cmd->as.insert->rowsDA = initI_Rows_DA(4);
    I_Values_DA* valuesDA = initI_Values_DA(4);
    pushI_Values_DA(valuesDA, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");

    I_Row row;
    row.valuesDA = valuesDA;
    pushI_Rows_DA(cmd->as.insert->rowsDA, row);

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("string is too long", cmd->errMsg);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_insert_into_one_column_one_row);
    RUN_TEST(test_insert_into_three_columns_one_row);
    RUN_TEST(test_insert_into_three_columns_one_row_order_different_to_schema);

    RUN_TEST(test_insert_into_one_column_three_rows);

    RUN_TEST(test_insert_into_table_not_found);
    RUN_TEST(test_insert_into_col_not_in_schema);
    RUN_TEST(test_insert_into_duplicate_col);
    RUN_TEST(test_insert_into_no_value_for_col);
    RUN_TEST(test_insert_into_int_value_not_int);
    RUN_TEST(test_insert_into_bool_value_not_bool);
    RUN_TEST(test_insert_into_string_value_too_long);

}
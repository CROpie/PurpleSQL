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

Command* makeSelectCommand(char* tableName) {
    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_INSERT;
    cmd->tableName = strdup(tableName);
    cmd->as.select = calloc(1, sizeof(S_Cmd));
}

void test_select_all_one_row_one_col(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = initTable_DA(4);
    Table* table = makeTable("myTable");
    pushTable_DA(tableDA, table);

    table->schema.colDefs = calloc(1, sizeof(ColDef));

    pushColDef(&table->schema, "id", TYPE_INT);

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    Row* row = calloc(1, sizeof(Row));
    row->isDeleted = false;

    row->values = calloc(1, sizeof(Value));
    row->values[0].as.intV = 47;

    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    table->pageDA->count++;
    serializeRowToPage(table, table->pageDA->pages[0], row);
    table->rowCount++;

    Command* cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = true;

    RowDA* rowDA = selectRecords(tableDA, cmd);
    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_INT(47, rowZero->values[0].as.intV);
}

void test_select_all_one_row_three_cols(void) {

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

    Row* row = calloc(1, sizeof(Row));
    row->isDeleted = false;

    row->values = calloc(3, sizeof(Value));
    row->values[0].as.intV = 47;
    row->values[1].as.strV = strdup("Chris");
    row->values[2].as.boolV = true;

    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    table->pageDA->count++;
    serializeRowToPage(table, table->pageDA->pages[0], row);
    table->rowCount++;

    Command* cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = true;

    RowDA* rowDA = selectRecords(tableDA, cmd);
    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_INT(47, rowZero->values[0].as.intV);
    TEST_ASSERT_EQUAL_STRING("Chris", rowZero->values[1].as.strV);
    TEST_ASSERT_EQUAL_INT(true, rowZero->values[2].as.boolV);
}

void test_select_all_three_rows_one_col(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = initTable_DA(4);
    Table* table = makeTable("myTable");
    pushTable_DA(tableDA, table);

    table->schema.colDefs = calloc(1, sizeof(ColDef));

    pushColDef(&table->schema, "id", TYPE_INT);

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    table->pageDA->count++;

    Row* row0 = calloc(1, sizeof(Row));
    row0->isDeleted = false;
    row0->values = calloc(1, sizeof(Value));
    row0->values[0].as.intV = 123;
    serializeRowToPage(table, table->pageDA->pages[0], row0);
    table->rowCount++;

    Row* row1 = calloc(1, sizeof(Row));
    row1->isDeleted = true;
    row1->values = calloc(1, sizeof(Value));
    row1->values[0].as.intV = 456;
    serializeRowToPage(table, table->pageDA->pages[0], row1);
    table->rowCount++;

    Row* row2 = calloc(1, sizeof(Row));
    row2->isDeleted = false;
    row2->values = calloc(1, sizeof(Value));
    row2->values[0].as.intV = 789;
    serializeRowToPage(table, table->pageDA->pages[0], row2);
    table->rowCount++;

    Command* cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = true;

    RowDA* rowDA = selectRecords(tableDA, cmd);
    Row* rowZero = rowDA->rows[0];
    Row* rowOne = rowDA->rows[1];
    Row* rowTwo = rowDA->rows[2];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_INT(123, rowZero->values[0].as.intV);

    TEST_ASSERT_EQUAL_INT(true, rowOne->isDeleted);
    TEST_ASSERT_EQUAL_INT(456, rowOne->values[0].as.intV);

    TEST_ASSERT_EQUAL_INT(false, rowTwo->isDeleted);
    TEST_ASSERT_EQUAL_INT(789, rowTwo->values[0].as.intV);
}

void test_select_one_one_row_three_cols(void) {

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

    Row* row = calloc(1, sizeof(Row));
    row->isDeleted = false;

    row->values = calloc(3, sizeof(Value));
    row->values[0].as.intV = 47;
    row->values[1].as.strV = strdup("Chris");
    row->values[2].as.boolV = true;

    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    table->pageDA->count++;
    serializeRowToPage(table, table->pageDA->pages[0], row);
    table->rowCount++;

    Command* cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = false;
    cmd->as.select->colDA = initS_Col_DA(4);
    pushS_Col_DA(cmd->as.select->colDA, "username");

    RowDA* rowDA = selectRecords(tableDA, cmd);
    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_STRING("Chris", rowZero->values[0].as.strV);

    // haven't found a good way to safely check selectedRows[0].values[1] == NULL
}

void test_select_two_random_order_one_row_three_cols(void) {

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

    Row* row = calloc(1, sizeof(Row));
    row->isDeleted = false;

    row->values = calloc(3, sizeof(Value));
    row->values[0].as.intV = 47;
    row->values[1].as.strV = strdup("Chris");
    row->values[2].as.boolV = true;

    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    table->pageDA->count++;
    serializeRowToPage(table, table->pageDA->pages[0], row);
    table->rowCount++;

    Command* cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = false;
    cmd->as.select->colDA = initS_Col_DA(4);
    pushS_Col_DA(cmd->as.select->colDA, "username");
    pushS_Col_DA(cmd->as.select->colDA, "id");

    RowDA* rowDA = selectRecords(tableDA, cmd);
    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_STRING("Chris", rowZero->values[0].as.strV);
    TEST_ASSERT_EQUAL_INT(47, rowZero->values[1].as.strV);
}

void test_select_all_three_rows_one_col_where_col_eq(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = initTable_DA(4);
    Table* table = makeTable("myTable");
    pushTable_DA(tableDA, table);

    table->schema.colDefs = calloc(1, sizeof(ColDef));

    pushColDef(&table->schema, "id", TYPE_INT);

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    table->pageDA->count++;

    Row* row0 = calloc(1, sizeof(Row));
    row0->isDeleted = false;
    row0->values = calloc(1, sizeof(Value));
    row0->values[0].as.intV = 123;
    serializeRowToPage(table, table->pageDA->pages[0], row0);
    table->rowCount++;

    Row* row1 = calloc(1, sizeof(Row));
    row1->isDeleted = false;
    row1->values = calloc(1, sizeof(Value));
    row1->values[0].as.intV = 456;
    serializeRowToPage(table, table->pageDA->pages[0], row1);
    table->rowCount++;

    Row* row2 = calloc(1, sizeof(Row));
    row2->isDeleted = false;
    row2->values = calloc(1, sizeof(Value));
    row2->values[0].as.intV = 789;
    serializeRowToPage(table, table->pageDA->pages[0], row2);
    table->rowCount++;

    Command* cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = true;
    cmd->as.select->w_clause = calloc(1, sizeof(W_Clause));
    cmd->as.select->w_clause->colName = strdup("id");
    cmd->as.select->w_clause->operator = OP_EQ;
    cmd->as.select->w_clause->value = strdup("456");

    RowDA* rowDA = selectRecords(tableDA, cmd);
    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_INT(456, rowZero->values[0].as.intV);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_select_all_one_row_one_col);
    RUN_TEST(test_select_all_one_row_three_cols);
    RUN_TEST(test_select_all_three_rows_one_col);

    RUN_TEST(test_select_one_one_row_three_cols);
    RUN_TEST(test_select_two_random_order_one_row_three_cols);

    RUN_TEST(test_select_all_three_rows_one_col_where_col_eq);
}
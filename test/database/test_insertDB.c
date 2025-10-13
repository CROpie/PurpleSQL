#include "./unity/src/unity.h"

#include "string.h"
#include "stdlib.h"

#include "database.h"

void setUp(void) {}

void tearDown(void) {}

void test_insert_into_one_column_one_row(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    push_TableDA(tableDA, table);

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable", 1, 1);

    // cmd cols
    push_ColDA(cmd->as.insert->colDA, make_Col("id", TYPE_UNDEFINED, -1, COL_NONE));

    // values
    ValueDA* valueDA = init_ValueDA(4);
    push_ValueDA(valueDA, make_Value("47"));

    // rows
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA));

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(true, isSuccess);
    TEST_ASSERT_NOT_NULL(table->pageDA->pages[0]);

    TEST_ASSERT_EQUAL_INT(1, table->rowCount);

    Row* rowZero = deserializeRowFromPage(table, 0);

    TEST_ASSERT_EQUAL_INT(47, rowZero->valueDA->values[0]->as.intV);

    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_insert_into_three_columns_one_row(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 3, 1);
    push_TableDA(tableDA, table);
    
    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("username", TYPE_VARCHAR, 64 + 1, COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("isAdmin", TYPE_BOOL, sizeof(bool), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int) + 65 + sizeof(bool);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable", 3, 1);

    // cmd cols
    push_ColDA(cmd->as.insert->colDA, make_Col("id", TYPE_UNDEFINED, -1, COL_NONE));
    push_ColDA(cmd->as.insert->colDA, make_Col("username", TYPE_UNDEFINED, -1, COL_NONE));
    push_ColDA(cmd->as.insert->colDA, make_Col("isAdmin", TYPE_UNDEFINED, -1, COL_NONE));

    // values
    ValueDA* valueDA = init_ValueDA(3);
    push_ValueDA(valueDA, make_Value("47"));
    push_ValueDA(valueDA, make_Value("chris"));
    push_ValueDA(valueDA, make_Value("true"));

    // rows
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA));

    // pre-assertions
    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    // assertions
    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(true, isSuccess);
    TEST_ASSERT_NOT_NULL(table->pageDA->pages[0]);

    TEST_ASSERT_EQUAL_INT(1, table->rowCount);

    int rowIndex = 0;

    Row* extractedRow = deserializeRowFromPage(table, rowIndex);

    TEST_ASSERT_EQUAL_INT(47, extractedRow->valueDA->values[0]->as.intV);
    TEST_ASSERT_EQUAL_STRING("chris", extractedRow->valueDA->values[1]->as.strV);
    TEST_ASSERT_EQUAL_INT(true, extractedRow->valueDA->values[2]->as.boolV);

    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_insert_into_three_columns_one_row_order_different_to_schema(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 3, 1);
    push_TableDA(tableDA, table);

    // schema cols
    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("username", TYPE_VARCHAR, 64 + 1, COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("isAdmin", TYPE_BOOL, sizeof(bool), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int) + 65 + sizeof(bool);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable", 3, 1);

    // cmd cols
    push_ColDA(cmd->as.insert->colDA, make_Col("username", TYPE_UNDEFINED, -1, COL_NONE));
    push_ColDA(cmd->as.insert->colDA, make_Col("isAdmin", TYPE_UNDEFINED, -1, COL_NONE));
    push_ColDA(cmd->as.insert->colDA, make_Col("id", TYPE_UNDEFINED, -1, COL_NONE));

    // cmd values
    ValueDA* valueDA = init_ValueDA(3);
    push_ValueDA(valueDA, make_Value("chris"));
    push_ValueDA(valueDA, make_Value("true"));
    push_ValueDA(valueDA, make_Value("47"));

    // cmd rows
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA));

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(true, isSuccess);
    TEST_ASSERT_NOT_NULL(table->pageDA->pages[0]);

    TEST_ASSERT_EQUAL_INT(1, table->rowCount);

    int rowIndex = 0;

    Row* extractedRow = deserializeRowFromPage(table, rowIndex);

    TEST_ASSERT_EQUAL_INT(47, extractedRow->valueDA->values[0]->as.intV);
    TEST_ASSERT_EQUAL_STRING("chris", extractedRow->valueDA->values[1]->as.strV);
    TEST_ASSERT_EQUAL_INT(true, extractedRow->valueDA->values[2]->as.boolV);

    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_insert_into_one_column_three_rows(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    // schema cols
    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable", 1, 3);

    // cmd cols
    push_ColDA(cmd->as.insert->colDA, make_Col("id", TYPE_UNDEFINED, -1, COL_NONE));

    // cmd values & rows
    ValueDA* valueDA1 = init_ValueDA(1);
    push_ValueDA(valueDA1, make_Value("2"));
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA1));

    ValueDA* valueDA2 = init_ValueDA(1);
    push_ValueDA(valueDA2, make_Value("4"));
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA2));

    ValueDA* valueDA3 = init_ValueDA(1);
    push_ValueDA(valueDA3, make_Value("8"));
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA3));

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(true, isSuccess);
    TEST_ASSERT_NOT_NULL(table->pageDA->pages[0]);

    TEST_ASSERT_EQUAL_INT(3, table->rowCount);

    Row* rowZero = deserializeRowFromPage(table, 0);
    Row* rowOne = deserializeRowFromPage(table, 1);
    Row* rowTwo = deserializeRowFromPage(table, 2);

    TEST_ASSERT_EQUAL_INT(2, rowZero->valueDA->values[0]->as.intV);
    TEST_ASSERT_EQUAL_INT(4, rowOne->valueDA->values[0]->as.intV);
    TEST_ASSERT_EQUAL_INT(8, rowTwo->valueDA->values[0]->as.intV);

    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_insert_into_three_columns_three_rows_id_autoinc_omitted(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 3, 1);
    push_TableDA(tableDA, table);
    
    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_AUTO_INCREMENT));
    push_ColDA(table->schema.colDA, make_Col("username", TYPE_VARCHAR, 64 + 1, COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("isAdmin", TYPE_BOOL, sizeof(bool), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int) + 65 + sizeof(bool);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable", 3, 1);

    // cmd cols
    push_ColDA(cmd->as.insert->colDA, make_Col("username", TYPE_UNDEFINED, -1, COL_NONE));
    push_ColDA(cmd->as.insert->colDA, make_Col("isAdmin", TYPE_UNDEFINED, -1, COL_NONE));

    // values
    ValueDA* valueDA1 = init_ValueDA(2);
    push_ValueDA(valueDA1, make_Value("chris"));
    push_ValueDA(valueDA1, make_Value("true"));
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA1));

    ValueDA* valueDA2 = init_ValueDA(2);
    push_ValueDA(valueDA2, make_Value("leah"));
    push_ValueDA(valueDA2, make_Value("false"));
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA2));

    ValueDA* valueDA3 = init_ValueDA(2);
    push_ValueDA(valueDA3, make_Value("archer"));
    push_ValueDA(valueDA3, make_Value("false"));
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA3));

    // pre-assertions
    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    // assertions
    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(true, isSuccess);
    TEST_ASSERT_NOT_NULL(table->pageDA->pages[0]);

    TEST_ASSERT_EQUAL_INT(3, table->rowCount);

    Row* extractedRowZero = deserializeRowFromPage(table, 0);
    Row* extractedRowOne = deserializeRowFromPage(table, 1);
    Row* extractedRowTwo = deserializeRowFromPage(table, 2);

    TEST_ASSERT_EQUAL_INT(0, extractedRowZero->valueDA->values[0]->as.intV);
    TEST_ASSERT_EQUAL_STRING("chris", extractedRowZero->valueDA->values[1]->as.strV);
    TEST_ASSERT_EQUAL_INT(true, extractedRowZero->valueDA->values[2]->as.boolV);

    TEST_ASSERT_EQUAL_INT(1, extractedRowOne->valueDA->values[0]->as.intV);
    TEST_ASSERT_EQUAL_STRING("leah", extractedRowOne->valueDA->values[1]->as.strV);
    TEST_ASSERT_EQUAL_INT(false, extractedRowOne->valueDA->values[2]->as.boolV);

    TEST_ASSERT_EQUAL_INT(2, extractedRowTwo->valueDA->values[0]->as.intV);
    TEST_ASSERT_EQUAL_STRING("archer", extractedRowTwo->valueDA->values[1]->as.strV);
    TEST_ASSERT_EQUAL_INT(false, extractedRowTwo->valueDA->values[2]->as.boolV);

    TEST_ASSERT_EQUAL_INT(3, table->autoIncValue);

    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_insert_into_three_columns_one_row_id_autoinc_included(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 3, 1);
    push_TableDA(tableDA, table);
    
    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_AUTO_INCREMENT));
    push_ColDA(table->schema.colDA, make_Col("username", TYPE_VARCHAR, 64 + 1, COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("isAdmin", TYPE_BOOL, sizeof(bool), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int) + 65 + sizeof(bool);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable", 3, 1);

    // cmd cols
    push_ColDA(cmd->as.insert->colDA, make_Col("id", TYPE_UNDEFINED, -1, COL_NONE));
    push_ColDA(cmd->as.insert->colDA, make_Col("username", TYPE_UNDEFINED, -1, COL_NONE));
    push_ColDA(cmd->as.insert->colDA, make_Col("isAdmin", TYPE_UNDEFINED, -1, COL_NONE));

    // values
    ValueDA* valueDA = init_ValueDA(3);
    push_ValueDA(valueDA, make_Value("47"));
    push_ValueDA(valueDA, make_Value("chris"));
    push_ValueDA(valueDA, make_Value("true"));

    // rows
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA));

    // pre-assertions
    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    // assertions
    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(true, isSuccess);
    TEST_ASSERT_NOT_NULL(table->pageDA->pages[0]);

    TEST_ASSERT_EQUAL_INT(1, table->rowCount);

    int rowIndex = 0;

    Row* extractedRow = deserializeRowFromPage(table, rowIndex);

    TEST_ASSERT_EQUAL_INT(47, extractedRow->valueDA->values[0]->as.intV);
    TEST_ASSERT_EQUAL_STRING("chris", extractedRow->valueDA->values[1]->as.strV);
    TEST_ASSERT_EQUAL_INT(true, extractedRow->valueDA->values[2]->as.boolV);

    TEST_ASSERT_EQUAL_INT(48, table->autoIncValue);

    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_insert_into_table_not_found(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myOtherTable", 1, 1);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("table not found", cmd->errMsg);

    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_insert_into_col_not_in_schema(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    // schema cols
    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable", 1, 1);

    // cmd cols
    push_ColDA(cmd->as.insert->colDA, make_Col("age", TYPE_UNDEFINED, -1, COL_NONE));

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("unrecognized column entered", cmd->errMsg);

    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_insert_into_duplicate_col(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 2, 1);
    push_TableDA(tableDA, table);

    // schema cols
    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("age", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + 2 * sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable", 2, 1);

    // cmd cols
    push_ColDA(cmd->as.insert->colDA, make_Col("age", TYPE_UNDEFINED, -1, COL_NONE));
    push_ColDA(cmd->as.insert->colDA, make_Col("age", TYPE_UNDEFINED, -1, COL_NONE));

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("duplicate column entered", cmd->errMsg);

    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_insert_into_no_value_for_col(void) {
    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 2, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("age", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + 2 * sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable", 2, 1);

    // cmd cols
    push_ColDA(cmd->as.insert->colDA, make_Col("id", TYPE_UNDEFINED, -1, COL_NONE));
    push_ColDA(cmd->as.insert->colDA, make_Col("age", TYPE_UNDEFINED, -1, COL_NONE));

    // cmd values & rows
    ValueDA* valueDA = init_ValueDA(1);
    push_ValueDA(valueDA, make_IntValue(2));
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA));

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("no value for a particular column", cmd->errMsg);

    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_insert_into_int_value_not_int(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable", 1, 1);

    // cmd cols
    push_ColDA(cmd->as.insert->colDA, make_Col("id", TYPE_UNDEFINED, -1, COL_NONE));

    // cmd values & rows
    ValueDA* valueDA = init_ValueDA(1);
    push_ValueDA(valueDA, make_Value("fourty-seven"));
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA));

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("int column has non-int value", cmd->errMsg);

    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_insert_into_bool_value_not_bool(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("isAdmin", TYPE_BOOL, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable", 1, 1);

    // cmd cols
    push_ColDA(cmd->as.insert->colDA, make_Col("isAdmin", TYPE_UNDEFINED, -1, COL_NONE));

    // cmd values & rows
    ValueDA* valueDA = init_ValueDA(1);
    push_ValueDA(valueDA, make_Value("47"));
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA));

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("bool column has non-bool value", cmd->errMsg);

    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_insert_into_string_value_too_long(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    // parser will store length + 1 to account for null terminator
    push_ColDA(table->schema.colDA, make_Col("username", TYPE_VARCHAR, 9 + 1, COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable", 1, 1);

    // cmd cols
    push_ColDA(cmd->as.insert->colDA, make_Col("username", TYPE_UNDEFINED, -1, COL_NONE));

    // cmd values & rows
    ValueDA* valueDA = init_ValueDA(1);
    push_ValueDA(valueDA, make_Value("1234567890"));
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA));

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("string is too long", cmd->errMsg);

    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_insert_into_autoinc_value_lower_than_stored(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);
    table->autoIncValue = 100;

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_AUTO_INCREMENT));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    push_TableDA(tableDA, table);

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable", 1, 1);

    // cmd cols
    push_ColDA(cmd->as.insert->colDA, make_Col("id", TYPE_UNDEFINED, -1, COL_NONE));

    // values
    ValueDA* valueDA = init_ValueDA(4);
    push_ValueDA(valueDA, make_Value("47"));

    // rows
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA));

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("value for auto_inc column is lower than current value", cmd->errMsg);

    free_TableDA(tableDA);
    free_Command(cmd);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_insert_into_one_column_one_row);
    RUN_TEST(test_insert_into_three_columns_one_row);
    RUN_TEST(test_insert_into_three_columns_one_row_order_different_to_schema);

    RUN_TEST(test_insert_into_one_column_three_rows);

    RUN_TEST(test_insert_into_three_columns_three_rows_id_autoinc_omitted);
    RUN_TEST(test_insert_into_three_columns_one_row_id_autoinc_included);

    RUN_TEST(test_insert_into_table_not_found);
    RUN_TEST(test_insert_into_col_not_in_schema);
    RUN_TEST(test_insert_into_duplicate_col);
    // RUN_TEST(test_insert_into_no_value_for_col);
    RUN_TEST(test_insert_into_int_value_not_int);
    RUN_TEST(test_insert_into_bool_value_not_bool);
    RUN_TEST(test_insert_into_string_value_too_long);

    RUN_TEST(test_insert_into_autoinc_value_lower_than_stored);

}
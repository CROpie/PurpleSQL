#include "./unity/src/unity.h"

#include "string.h"
#include "stdlib.h"

#include "database.h"

void setUp(void) {}

void tearDown(void) {}

void test_insert_into_one_column_one_row(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable");
    push_TableDA(tableDA, table);

    table->schema.colDA = init_ColDA(1);
    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cmd cols
    cmd->as.insert->colDA = init_ColDA(4);
    push_ColDA(cmd->as.insert->colDA, make_Col("id", TYPE_UNDEFINED));

    // values
    ValueDA* valueDA = init_ValueDA(4);
    push_ValueDA(valueDA, make_Value("47"));

    // rows
    cmd->as.insert->rowsDA = init_RowDA(4);
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA));

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(true, isSuccess);
    TEST_ASSERT_NOT_NULL(table->pageDA->pages[0]);

    TEST_ASSERT_EQUAL_INT(1, table->rowCount);

    Row* rowZero = deserializeRowFromPage(table, 0);

    TEST_ASSERT_EQUAL_INT(47, rowZero->valueDA->values[0]->as.intV);
}

void test_insert_into_three_columns_one_row(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable");
    push_TableDA(tableDA, table);
    
    table->schema.colDA = init_ColDA(3);
    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT));
    push_ColDA(table->schema.colDA, make_Col("username", TYPE_VARCHAR));
    push_ColDA(table->schema.colDA, make_Col("isAdmin", TYPE_BOOL));

    table->schema.rowSize = sizeof(bool) + sizeof(int) + VARCHAR + sizeof(bool);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cmd cols
    cmd->as.insert->colDA = init_ColDA(3);
    push_ColDA(cmd->as.insert->colDA, make_Col("id", TYPE_UNDEFINED));
    push_ColDA(cmd->as.insert->colDA, make_Col("username", TYPE_UNDEFINED));
    push_ColDA(cmd->as.insert->colDA, make_Col("isAdmin", TYPE_UNDEFINED));

    // values
    ValueDA* valueDA = init_ValueDA(3);
    push_ValueDA(valueDA, make_Value("47"));
    push_ValueDA(valueDA, make_Value("chris"));
    push_ValueDA(valueDA, make_Value("true"));

    // rows
    cmd->as.insert->rowsDA = init_RowDA(4);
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

}

void test_insert_into_three_columns_one_row_order_different_to_schema(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable");
    push_TableDA(tableDA, table);

    // schema cols
    table->schema.colDA = init_ColDA(3);
    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT));
    push_ColDA(table->schema.colDA, make_Col("username", TYPE_VARCHAR));
    push_ColDA(table->schema.colDA, make_Col("isAdmin", TYPE_BOOL));

    table->schema.rowSize = sizeof(bool) + sizeof(int) + VARCHAR + sizeof(bool);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cmd cols
    cmd->as.insert->colDA = init_ColDA(3);
    push_ColDA(cmd->as.insert->colDA, make_Col("username", TYPE_UNDEFINED));
    push_ColDA(cmd->as.insert->colDA, make_Col("isAdmin", TYPE_UNDEFINED));
    push_ColDA(cmd->as.insert->colDA, make_Col("id", TYPE_UNDEFINED));

    // cmd values
    ValueDA* valueDA = init_ValueDA(3);
    push_ValueDA(valueDA, make_Value("chris"));
    push_ValueDA(valueDA, make_Value("true"));
    push_ValueDA(valueDA, make_Value("47"));

    // cmd rows
    cmd->as.insert->rowsDA = init_RowDA(4);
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
}

void test_insert_into_one_column_three_rows(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable");
    push_TableDA(tableDA, table);

    // schema cols
    table->schema.colDA = init_ColDA(1);
    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cmd cols
    cmd->as.insert->colDA = init_ColDA(1);
    push_ColDA(cmd->as.insert->colDA, make_Col("id", TYPE_UNDEFINED));

    // cmd values & rows
    cmd->as.insert->rowsDA = init_RowDA(3);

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
}

void test_insert_into_table_not_found(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable");
    push_TableDA(tableDA, table);

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myOtherTable");

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("table not found", cmd->errMsg);
}

void test_insert_into_col_not_in_schema(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable");
    push_TableDA(tableDA, table);

    // schema cols
    table->schema.colDA = init_ColDA(1);
    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cmd cols
    cmd->as.insert->colDA = init_ColDA(1);
    push_ColDA(cmd->as.insert->colDA, make_Col("age", TYPE_UNDEFINED));

    TEST_ASSERT_NULL(table->pageDA->pages[0]);

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("unrecognized column entered", cmd->errMsg);
}

void test_insert_into_duplicate_col(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable");
    push_TableDA(tableDA, table);

    // schema cols
    table->schema.colDA = init_ColDA(2);
    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT));
    push_ColDA(table->schema.colDA, make_Col("age", TYPE_INT));

    table->schema.rowSize = sizeof(bool) + 2 * sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cmd cols
    cmd->as.insert->colDA = init_ColDA(1);
    push_ColDA(cmd->as.insert->colDA, make_Col("age", TYPE_UNDEFINED));
    push_ColDA(cmd->as.insert->colDA, make_Col("age", TYPE_UNDEFINED));

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("duplicate column entered", cmd->errMsg);
}

void test_insert_into_no_value_for_col(void) {
    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable");
    push_TableDA(tableDA, table);

    table->schema.colDA = init_ColDA(2);
    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT));
    push_ColDA(table->schema.colDA, make_Col("age", TYPE_INT));

    table->schema.rowSize = sizeof(bool) + 2 * sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cmd cols
    cmd->as.insert->colDA = init_ColDA(1);
    push_ColDA(cmd->as.insert->colDA, make_Col("id", TYPE_UNDEFINED));
    push_ColDA(cmd->as.insert->colDA, make_Col("age", TYPE_UNDEFINED));

    // cmd values & rows
    cmd->as.insert->rowsDA = init_RowDA(3);

    ValueDA* valueDA = init_ValueDA(1);
    push_ValueDA(valueDA, make_IntValue(2));
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA));

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("no value for a particular column", cmd->errMsg);
}

void test_insert_into_int_value_not_int(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable");
    push_TableDA(tableDA, table);

    table->schema.colDA = init_ColDA(2);
    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cmd cols
    cmd->as.insert->colDA = init_ColDA(1);
    push_ColDA(cmd->as.insert->colDA, make_Col("id", TYPE_UNDEFINED));

    // cmd values & rows
    cmd->as.insert->rowsDA = init_RowDA(3);

    ValueDA* valueDA = init_ValueDA(1);
    push_ValueDA(valueDA, make_Value("fourty-seven"));
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA));

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("int column has non-int value", cmd->errMsg);
}

void test_insert_into_bool_value_not_bool(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable");
    push_TableDA(tableDA, table);

    table->schema.colDA = init_ColDA(2);
    push_ColDA(table->schema.colDA, make_Col("isAdmin", TYPE_BOOL));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cmd cols
    cmd->as.insert->colDA = init_ColDA(1);
    push_ColDA(cmd->as.insert->colDA, make_Col("isAdmin", TYPE_UNDEFINED));

    // cmd values & rows
    cmd->as.insert->rowsDA = init_RowDA(3);

    ValueDA* valueDA = init_ValueDA(1);
    push_ValueDA(valueDA, make_Value("47"));
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA));

    bool isSuccess = insertRecord(tableDA, cmd);

    TEST_ASSERT_EQUAL_INT(false, isSuccess);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("bool column has non-bool value", cmd->errMsg);
}

void test_insert_into_string_value_too_long(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable");
    push_TableDA(tableDA, table);

    table->schema.colDA = init_ColDA(2);
    push_ColDA(table->schema.colDA, make_Col("username", TYPE_VARCHAR));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // INSERT STRUCT
    Command* cmd = makeInsertCommand("myTable");

    // cmd cols
    cmd->as.insert->colDA = init_ColDA(1);
    push_ColDA(cmd->as.insert->colDA, make_Col("username", TYPE_UNDEFINED));

    // cmd values & rows
    cmd->as.insert->rowsDA = init_RowDA(3);

    ValueDA* valueDA = init_ValueDA(1);
    push_ValueDA(valueDA, make_Value("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"));
    push_RowDA(cmd->as.insert->rowsDA, make_Row(false, valueDA));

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
    // RUN_TEST(test_insert_into_no_value_for_col);
    RUN_TEST(test_insert_into_int_value_not_int);
    RUN_TEST(test_insert_into_bool_value_not_bool);
    RUN_TEST(test_insert_into_string_value_too_long);

}
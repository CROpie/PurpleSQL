#include "./unity/src/unity.h"

#include "string.h"
#include "stdlib.h"

#include "database.h"

void setUp(void) {}

void tearDown(void) {}

void test_select_all_one_row_one_col(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // SELECT STRUCT
    Command* cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = true;

    // PAGE VALUES
    ValueDA* valueDA = init_ValueDA(4);
    push_ValueDA(valueDA, make_IntValue(47));

    Row* row = make_Row(false, valueDA);

    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    serializeRowToPage(table, table->pageDA->pages[0], row);
    table->pageDA->count++;
    table->rowCount++;

    SelectResponse* selectResponse = selectRecords(tableDA, cmd);
    RowDA* rowDA = selectResponse->rowDA;

    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_INT(47, rowZero->valueDA->values[0]->as.intV);

    free_TableDA(tableDA);
    free_SelectResponse(selectResponse);
    free_Command(cmd);
}

void test_select_all_one_row_three_cols(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 3, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("username", TYPE_VARCHAR, 64 + 1, COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("isAdmin", TYPE_BOOL, sizeof(bool), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int) + 65 + sizeof(bool);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // SELECT STRUCT
    Command* cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = true;

    // PAGE VALUES
    ValueDA* valueDA = init_ValueDA(4);
    push_ValueDA(valueDA, make_IntValue(47));
    push_ValueDA(valueDA, make_Value("Chris"));
    push_ValueDA(valueDA, make_BoolValue(true));

    Row* row = make_Row(false, valueDA);

    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    table->pageDA->count++;
    serializeRowToPage(table, table->pageDA->pages[0], row);
    table->rowCount++;

    SelectResponse* selectResponse = selectRecords(tableDA, cmd);
    RowDA* rowDA = selectResponse->rowDA;

    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_INT(47, rowZero->valueDA->values[0]->as.intV);
    TEST_ASSERT_EQUAL_STRING("Chris", rowZero->valueDA->values[1]->as.strV);
    TEST_ASSERT_EQUAL_INT(true, rowZero->valueDA->values[2]->as.boolV);

    free_TableDA(tableDA);
    free_SelectResponse(selectResponse);
    free_Command(cmd);
}

void test_select_all_three_rows_one_col(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // SELECT STRUCT
    Command* cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = true;

    // PAGE VALUES
    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    table->pageDA->count++;

    ValueDA* valueDA1 = init_ValueDA(1);
    push_ValueDA(valueDA1, make_IntValue(123));
    Row* row1 = make_Row(false, valueDA1);
    serializeRowToPage(table, table->pageDA->pages[0], row1);
    table->rowCount++;

    ValueDA* valueDA2 = init_ValueDA(1);
    push_ValueDA(valueDA2, make_IntValue(456));
    Row* row2 = make_Row(false, valueDA2);
    serializeRowToPage(table, table->pageDA->pages[0], row2);
    table->rowCount++;

    ValueDA* valueDA3 = init_ValueDA(1);
    push_ValueDA(valueDA3, make_IntValue(789));
    Row* row3 = make_Row(false, valueDA3);
    serializeRowToPage(table, table->pageDA->pages[0], row3);
    table->rowCount++;

    SelectResponse* selectResponse = selectRecords(tableDA, cmd);
    RowDA* rowDA = selectResponse->rowDA;

    Row* rowZero = rowDA->rows[0];
    Row* rowOne = rowDA->rows[1];
    Row* rowTwo = rowDA->rows[2];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_INT(123, rowZero->valueDA->values[0]->as.intV);

    TEST_ASSERT_EQUAL_INT(false, rowOne->isDeleted);
    TEST_ASSERT_EQUAL_INT(456, rowOne->valueDA->values[0]->as.intV);

    TEST_ASSERT_EQUAL_INT(false, rowTwo->isDeleted);
    TEST_ASSERT_EQUAL_INT(789, rowTwo->valueDA->values[0]->as.intV);

    free_TableDA(tableDA);
    free_SelectResponse(selectResponse);
    free_Command(cmd);
}

void test_select_one_one_row_three_cols(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 3, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("username", TYPE_VARCHAR, 64 + 1, COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("isAdmin", TYPE_BOOL, sizeof(bool), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int) + 65 + sizeof(bool);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // PAGE VALUES
    ValueDA* valueDA = init_ValueDA(4);
    push_ValueDA(valueDA, make_IntValue(47));
    push_ValueDA(valueDA, make_Value("Chris"));
    push_ValueDA(valueDA, make_BoolValue(true));

    Row* row = make_Row(false, valueDA);

    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    serializeRowToPage(table, table->pageDA->pages[0], row);
    table->pageDA->count++;
    table->rowCount++;

    // SELECT STRUCT
    Command* cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = false;
    cmd->as.select->colDA = init_ColDA(4);
    push_ColDA(cmd->as.select->colDA, make_Col("username", TYPE_UNDEFINED, -1, COL_NONE));

    // ASSERTIONS
    SelectResponse* selectResponse = selectRecords(tableDA, cmd);
    RowDA* rowDA = selectResponse->rowDA;

    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_STRING("Chris", rowZero->valueDA->values[0]->as.strV);
    // haven't found a good way to safely check that other values are NULL

    free_TableDA(tableDA);
    free_SelectResponse(selectResponse);
    free_Command(cmd);
}

void test_select_two_random_order_one_row_three_cols(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 3, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("username", TYPE_VARCHAR, 64 + 1, COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("isAdmin", TYPE_BOOL, sizeof(bool), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int) + 65 + sizeof(bool);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // PAGE VALUES
    ValueDA* valueDA = init_ValueDA(4);
    push_ValueDA(valueDA, make_IntValue(47));
    push_ValueDA(valueDA, make_Value("Chris"));
    push_ValueDA(valueDA, make_BoolValue(true));

    Row* row = make_Row(false, valueDA);

    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    serializeRowToPage(table, table->pageDA->pages[0], row);
    table->pageDA->count++;
    table->rowCount++;

    // SELECT STRUCT
    Command* cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = false;
    cmd->as.select->colDA = init_ColDA(2);
    push_ColDA(cmd->as.select->colDA, make_Col("username", TYPE_UNDEFINED, -1, COL_NONE));
    push_ColDA(cmd->as.select->colDA, make_Col("id", TYPE_UNDEFINED, -1, COL_NONE));

    // ASSERTIONS
    SelectResponse* selectResponse = selectRecords(tableDA, cmd);
    RowDA* rowDA = selectResponse->rowDA;

    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);

    // rows will be in schema order not cmd order
    TEST_ASSERT_EQUAL_INT(47, rowZero->valueDA->values[0]->as.intV);
    TEST_ASSERT_EQUAL_STRING("Chris", rowZero->valueDA->values[1]->as.strV);


    free_TableDA(tableDA);
    free_SelectResponse(selectResponse);
    free_Command(cmd);
}

void test_select_all_three_rows_one_col_where_col_eq(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // PAGE VALUES
    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    table->pageDA->count++;

    ValueDA* valueDA1 = init_ValueDA(1);
    push_ValueDA(valueDA1, make_IntValue(123));
    Row* row1 = make_Row(false, valueDA1);
    serializeRowToPage(table, table->pageDA->pages[0], row1);
    table->rowCount++;

    ValueDA* valueDA2 = init_ValueDA(1);
    push_ValueDA(valueDA2, make_IntValue(456));
    Row* row2 = make_Row(false, valueDA2);
    serializeRowToPage(table, table->pageDA->pages[0], row2);
    table->rowCount++;

    ValueDA* valueDA3 = init_ValueDA(1);
    push_ValueDA(valueDA3, make_IntValue(789));
    Row* row3 = make_Row(false, valueDA3);
    serializeRowToPage(table, table->pageDA->pages[0], row3);
    table->rowCount++;

    // SELECT STRUCT
    Command* cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = true;
    cmd->as.select->w_clause = calloc(1, sizeof(W_Clause));
    cmd->as.select->w_clause->col = calloc(1, sizeof(Col));
    cmd->as.select->w_clause->col->name = strdup("id");
    cmd->as.select->w_clause->col->tableName = NULL;
    cmd->as.select->w_clause->operator = OP_EQ;
    cmd->as.select->w_clause->value = strdup("456");

    SelectResponse* selectResponse = selectRecords(tableDA, cmd);
    RowDA* rowDA = selectResponse->rowDA;
    
    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_INT(456, rowZero->valueDA->values[0]->as.intV);

    free_TableDA(tableDA);
    free_SelectResponse(selectResponse);
    free_Command(cmd);
}

// JOIN
void test_select_join_on_row_three_col_tables(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = init_TableDA(2);
    Table* table = make_Table("myTable", 3, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("password", TYPE_VARCHAR, 64 + 1, COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("isAdmin", TYPE_BOOL, sizeof(bool), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int) + 65 + sizeof(bool);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    Table* table2 = make_Table("myTableTwo", 3, 1);
    push_TableDA(tableDA, table2);

    push_ColDA(table2->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table2->schema.colDA, make_Col("firstname", TYPE_VARCHAR, 64 + 1, COL_NONE));
    push_ColDA(table2->schema.colDA, make_Col("surname", TYPE_VARCHAR, 64 + 1, COL_NONE));

    table2->schema.rowSize = sizeof(bool) + sizeof(int) + 65 + 65;
    table2->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // SELECT STRUCT
    Command* cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = true;
    cmd->as.select->j_clause = calloc(1, sizeof(J_Clause));
    cmd->as.select->j_clause->colA = calloc(1, sizeof(Col));
    cmd->as.select->j_clause->colB = calloc(1, sizeof(Col));
    cmd->as.select->j_clause->colA->tableName = strdup("myTable");
    cmd->as.select->j_clause->colA->name = strdup("id");
    cmd->as.select->j_clause->colB->tableName = strdup("myTableTwo");
    cmd->as.select->j_clause->colB->name = strdup("id");
    cmd->as.select->j_clause->operator = OP_EQ;
    cmd->as.select->j_clause->tableName = strdup("myTableTwo");

    // PAGE VALUES
    ValueDA* valueDA = init_ValueDA(4);
    push_ValueDA(valueDA, make_IntValue(0));
    push_ValueDA(valueDA, make_Value("mypassword"));
    push_ValueDA(valueDA, make_BoolValue(true));

    Row* row = make_Row(false, valueDA);

    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    table->pageDA->count++;
    serializeRowToPage(table, table->pageDA->pages[0], row);
    table->rowCount++;

    ValueDA* valueDA2 = init_ValueDA(4);
    push_ValueDA(valueDA2, make_IntValue(0));
    push_ValueDA(valueDA2, make_Value("Chris"));
    push_ValueDA(valueDA2, make_Value("Opie"));

    Row* row2 = make_Row(false, valueDA2);

    table2->pageDA->pages[0] = calloc(1, sizeof(Page));
    table2->pageDA->count++;
    serializeRowToPage(table2, table2->pageDA->pages[0], row2);
    table2->rowCount++;

    SelectResponse* selectResponse = selectRecords(tableDA, cmd);
    RowDA* rowDA = selectResponse->rowDA;

    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_INT(0, rowZero->valueDA->values[0]->as.intV);
    TEST_ASSERT_EQUAL_STRING("mypassword", rowZero->valueDA->values[1]->as.strV);
    TEST_ASSERT_EQUAL_INT(true, rowZero->valueDA->values[2]->as.boolV);
    TEST_ASSERT_EQUAL_INT(0, rowZero->valueDA->values[3]->as.intV);
    TEST_ASSERT_EQUAL_STRING("Chris", rowZero->valueDA->values[4]->as.strV);
    TEST_ASSERT_EQUAL_STRING("Opie", rowZero->valueDA->values[5]->as.strV);

    free_TableDA(tableDA);
    free_SelectResponse(selectResponse);
    free_Command(cmd);
}

int main(void) {
    UNITY_BEGIN();
    // no clauses
    RUN_TEST(test_select_all_one_row_one_col);
    RUN_TEST(test_select_all_one_row_three_cols);
    RUN_TEST(test_select_all_three_rows_one_col);

    RUN_TEST(test_select_one_one_row_three_cols);
    RUN_TEST(test_select_two_random_order_one_row_three_cols);

    // where clause
    RUN_TEST(test_select_all_three_rows_one_col_where_col_eq);

    // join clause
    RUN_TEST(test_select_join_on_row_three_col_tables);

    // join + where clause
}
#include "./unity/src/unity.h"

#include "string.h"
#include "stdlib.h"

#include "database.h"

TableDA* tableDA;
Command* cmd;
SelectResponse* selectResponse;

void setUp(void) {}

void tearDown(void) {
    free_TableDA(tableDA);
    // selectResponse is NULL on error
    if (selectResponse) free_SelectResponse(selectResponse);
    free_Command(cmd);
}


/* * (SELALL) */
void test_select_all_one_row_one_col(void) {

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // SELECT STRUCT
    cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = true;

    // PAGE VALUES
    ValueDA* valueDA = init_ValueDA(4);
    push_ValueDA(valueDA, make_IntValue(47));

    Row* row = make_Row(false, valueDA);

    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    serializeRowToPage(table, table->pageDA->pages[0], row);
    table->pageDA->count++;
    table->rowCount++;

    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NOT_NULL(selectResponse);

    RowDA* rowDA = selectResponse->rowDA;

    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_INT(47, rowZero->valueDA->values[0]->as.intV);
}

void test_select_all_one_row_three_cols(void) {

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 3, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("username", TYPE_VARCHAR, 64 + 1, COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("isAdmin", TYPE_BOOL, sizeof(bool), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int) + 65 + sizeof(bool);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // SELECT STRUCT
    cmd = makeSelectCommand("myTable");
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

    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NOT_NULL(selectResponse);

    RowDA* rowDA = selectResponse->rowDA;

    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_INT(47, rowZero->valueDA->values[0]->as.intV);
    TEST_ASSERT_EQUAL_STRING("Chris", rowZero->valueDA->values[1]->as.strV);
    TEST_ASSERT_EQUAL_INT(true, rowZero->valueDA->values[2]->as.boolV);
}

void test_select_all_three_rows_one_col(void) {

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // SELECT STRUCT
    cmd = makeSelectCommand("myTable");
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

    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NOT_NULL(selectResponse);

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
}

void test_select_unknown_table(void) {

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(1);

    // SELECT STRUCT
    cmd = makeSelectCommand("myOtherTable");

    selectResponse = selectRecords(tableDA, cmd);

    TEST_ASSERT_NULL(selectResponse);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("table not found", cmd->errMsg);
}

/* SELCOL */
void test_select_one_one_row_three_cols(void) {

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(1);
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
    cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = false;
    cmd->as.select->colDA = init_ColDA(4);
    push_ColDA(cmd->as.select->colDA, make_Col("username", TYPE_UNDEFINED, -1, COL_NONE));

    // ASSERTIONS
    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NOT_NULL(selectResponse);

    RowDA* rowDA = selectResponse->rowDA;

    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_STRING("Chris", rowZero->valueDA->values[0]->as.strV);
    // haven't found a good way to safely check that other values are NULL
}

void test_select_two_random_order_one_row_three_cols(void) {

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(1);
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
    cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = false;
    cmd->as.select->colDA = init_ColDA(2);
    push_ColDA(cmd->as.select->colDA, make_Col("username", TYPE_UNDEFINED, -1, COL_NONE));
    push_ColDA(cmd->as.select->colDA, make_Col("id", TYPE_UNDEFINED, -1, COL_NONE));

    // ASSERTIONS
    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NOT_NULL(selectResponse);

    RowDA* rowDA = selectResponse->rowDA;

    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);

    // rows will be in schema order not cmd order
    TEST_ASSERT_EQUAL_INT(47, rowZero->valueDA->values[0]->as.intV);
    TEST_ASSERT_EQUAL_STRING("Chris", rowZero->valueDA->values[1]->as.strV);
}

void test_select_unknown_column(void) {

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // SELECT STRUCT
    cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = false;
    cmd->as.select->colDA = init_ColDA(1);
    push_ColDA(cmd->as.select->colDA, make_Col("user_id", TYPE_UNDEFINED, -1, COL_NONE));

    selectResponse = selectRecords(tableDA, cmd);

    TEST_ASSERT_NULL(selectResponse);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("column not found", cmd->errMsg);
}

void test_select_same_col_twice(void) {

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // SELECT STRUCT
    cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = false;
    cmd->as.select->colDA = init_ColDA(1);
    push_ColDA(cmd->as.select->colDA, make_Col("id", TYPE_UNDEFINED, -1, COL_NONE));
    push_ColDA(cmd->as.select->colDA, make_Col("id", TYPE_UNDEFINED, -1, COL_NONE));

    selectResponse = selectRecords(tableDA, cmd);

    TEST_ASSERT_NULL(selectResponse);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("column requested more than once", cmd->errMsg);
}

/* WHERE */
void test_select_all_three_rows_one_col_where_col_eq(void) {

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(1);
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
    cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = true;
    cmd->as.select->w_clause = calloc(1, sizeof(W_Clause));
    cmd->as.select->w_clause->col = calloc(1, sizeof(Col));
    cmd->as.select->w_clause->col->name = strdup("id");
    cmd->as.select->w_clause->col->tableName = NULL;
    cmd->as.select->w_clause->operator = OP_EQ;
    cmd->as.select->w_clause->value = strdup("456");

    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NOT_NULL(selectResponse);

    RowDA* rowDA = selectResponse->rowDA;
    
    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_INT(456, rowZero->valueDA->values[0]->as.intV);
}

void test_select_all_where_col_doesnt_exist(void) {

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // SELECT STRUCT
    cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = true;
    cmd->as.select->w_clause = calloc(1, sizeof(W_Clause));
    cmd->as.select->w_clause->col = calloc(1, sizeof(Col));
    cmd->as.select->w_clause->col->name = strdup("user_id");
    cmd->as.select->w_clause->col->tableName = NULL;
    cmd->as.select->w_clause->operator = OP_EQ;
    cmd->as.select->w_clause->value = strdup("456");

    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NULL(selectResponse);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("column specified in where clause not found", cmd->errMsg);
}

void test_select_all_where_col_int_value_not_int(void) {

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(1);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // SELECT STRUCT
    cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = true;
    cmd->as.select->w_clause = calloc(1, sizeof(W_Clause));
    cmd->as.select->w_clause->col = calloc(1, sizeof(Col));
    cmd->as.select->w_clause->col->name = strdup("id");
    cmd->as.select->w_clause->col->tableName = NULL;
    cmd->as.select->w_clause->operator = OP_EQ;
    cmd->as.select->w_clause->value = strdup("hello");

    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NULL(selectResponse);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("int column has non-int value", cmd->errMsg);
}

// JOIN
void test_select_all_join_one_row_three_col(void) {

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(2);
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
    cmd = makeSelectCommand("myTable");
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

    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NOT_NULL(selectResponse);

    RowDA* rowDA = selectResponse->rowDA;

    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_INT(0, rowZero->valueDA->values[0]->as.intV);
    TEST_ASSERT_EQUAL_STRING("mypassword", rowZero->valueDA->values[1]->as.strV);
    TEST_ASSERT_EQUAL_INT(true, rowZero->valueDA->values[2]->as.boolV);
    TEST_ASSERT_EQUAL_INT(0, rowZero->valueDA->values[3]->as.intV);
    TEST_ASSERT_EQUAL_STRING("Chris", rowZero->valueDA->values[4]->as.strV);
    TEST_ASSERT_EQUAL_STRING("Opie", rowZero->valueDA->values[5]->as.strV);
}

void test_select_join_join_table_doesnt_exist(void) {

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(2);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // SELECT STRUCT
    cmd = makeSelectCommand("myTable");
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

    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NULL(selectResponse);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("table to join with not found", cmd->errMsg);
}


void test_select_join_col_type_mismatch(void) {

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(2);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    Table* table2 = make_Table("myTableTwo", 3, 1);
    push_TableDA(tableDA, table2);

    push_ColDA(table2->schema.colDA, make_Col("firstname", TYPE_VARCHAR, 64 + 1, COL_NONE));

    table2->schema.rowSize = sizeof(bool) + 65;
    table2->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // SELECT STRUCT
    cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = true;
    cmd->as.select->j_clause = calloc(1, sizeof(J_Clause));

    cmd->as.select->j_clause->colA = calloc(1, sizeof(Col));
    cmd->as.select->j_clause->colA->tableName = strdup("myTable");
    cmd->as.select->j_clause->colA->name = strdup("id");

    cmd->as.select->j_clause->colB = calloc(1, sizeof(Col));
    cmd->as.select->j_clause->colB->tableName = strdup("myTableTwo");
    cmd->as.select->j_clause->colB->name = strdup("firstname");

    cmd->as.select->j_clause->operator = OP_EQ;

    cmd->as.select->j_clause->tableName = strdup("myTableTwo");

    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NULL(selectResponse);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("type mismatch between columns to join", cmd->errMsg);
}

/* JOIN + SELCOL */
void test_select_join_one_col(void) {

    /* SELECT myTable.firstname FROM myTable JOIN myTableTwo ON myTable.id = myTableTwo.id; */

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(2);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("firstname", TYPE_VARCHAR, 64 + 1, COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int) + 65;
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    Table* table2 = make_Table("myTableTwo", 2, 1);
    push_TableDA(tableDA, table2);

    push_ColDA(table2->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table2->schema.rowSize = sizeof(bool) + sizeof(int);
    table2->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // SELECT STRUCT
    cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = false;

    cmd->as.select->colDA = init_ColDA(1);
    push_ColDA(cmd->as.select->colDA, make_Col("firstname", TYPE_UNDEFINED, -1, COL_NONE));
    cmd->as.select->colDA->cols[0]->tableName = strdup("myTable");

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
    ValueDA* valueDA = init_ValueDA(2);
    push_ValueDA(valueDA, make_IntValue(0));
    push_ValueDA(valueDA, make_Value("Chris"));

    Row* row = make_Row(false, valueDA);

    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    table->pageDA->count++;
    serializeRowToPage(table, table->pageDA->pages[0], row);
    table->rowCount++;

    ValueDA* valueDA2 = init_ValueDA(1);
    push_ValueDA(valueDA2, make_IntValue(0));

    Row* row2 = make_Row(false, valueDA2);

    table2->pageDA->pages[0] = calloc(1, sizeof(Page));
    table2->pageDA->count++;
    serializeRowToPage(table2, table2->pageDA->pages[0], row2);
    table2->rowCount++;

    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NOT_NULL(selectResponse);

    RowDA* rowDA = selectResponse->rowDA;

    Row* rowZero = rowDA->rows[0];

    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_STRING("Chris", rowZero->valueDA->values[0]->as.strV);
}

void test_select_join_col_only_exists_in_wrong_table(void) {

    /* SELECT myTable.firstname FROM myTable JOIN myTableTwo ON myTable.id = myTableTwo.id; */

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(2);
    Table* table = make_Table("myTable", 1, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + 65;
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    Table* table2 = make_Table("myTableTwo", 2, 1);
    push_TableDA(tableDA, table2);

    push_ColDA(table2->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table2->schema.colDA, make_Col("firstname", TYPE_VARCHAR, 64 + 1, COL_NONE));

    table2->schema.rowSize = sizeof(bool) + 65;
    table2->schema.rowsPerPage = PAGE_SIZE / table2->schema.rowSize;

    // SELECT STRUCT
    cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = false;
    cmd->as.select->colDA = init_ColDA(1);
    push_ColDA(cmd->as.select->colDA, make_Col("firstname", TYPE_UNDEFINED, -1, COL_NONE));
    cmd->as.select->colDA->cols[0]->tableName = strdup("myTable");
    cmd->as.select->j_clause = calloc(1, sizeof(J_Clause));
    cmd->as.select->j_clause->colA = calloc(1, sizeof(Col));
    cmd->as.select->j_clause->colB = calloc(1, sizeof(Col));
    cmd->as.select->j_clause->colA->tableName = strdup("myTable");
    cmd->as.select->j_clause->colA->name = strdup("id");
    cmd->as.select->j_clause->colB->tableName = strdup("myTableTwo");
    cmd->as.select->j_clause->colB->name = strdup("id");
    cmd->as.select->j_clause->operator = OP_EQ;
    cmd->as.select->j_clause->tableName = strdup("myTableTwo");

    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NULL(selectResponse);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("column not found", cmd->errMsg);
}

void test_select_join_one_col_ambiguous_sel_col(void) {

    /* SELECT firstname FROM myTable JOIN myTableTwo ON myTable.id = myTableTwo.id; */

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(2);
    Table* table = make_Table("myTable", 2, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("firstname", TYPE_VARCHAR, 64 + 1, COL_NONE));

    table->schema.rowSize = sizeof(bool) + 65;
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    Table* table2 = make_Table("myTableTwo", 2, 1);
    push_TableDA(tableDA, table2);

    push_ColDA(table2->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table2->schema.colDA, make_Col("firstname", TYPE_VARCHAR, 64 + 1, COL_NONE));

    table2->schema.rowSize = sizeof(bool) + 65;
    table2->schema.rowsPerPage = PAGE_SIZE / table2->schema.rowSize;

    // SELECT STRUCT
    cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = false;
    cmd->as.select->colDA = init_ColDA(1);
    push_ColDA(cmd->as.select->colDA, make_Col("firstname", TYPE_UNDEFINED, -1, COL_NONE));

    cmd->as.select->j_clause = calloc(1, sizeof(J_Clause));
    cmd->as.select->j_clause->colA = calloc(1, sizeof(Col));
    cmd->as.select->j_clause->colA->tableName = strdup("myTable");
    cmd->as.select->j_clause->colA->name = strdup("id");

    cmd->as.select->j_clause->colB = calloc(1, sizeof(Col));
    cmd->as.select->j_clause->colB->tableName = strdup("myTableTwo");
    cmd->as.select->j_clause->colB->name = strdup("id");

    cmd->as.select->j_clause->operator = OP_EQ;
    cmd->as.select->j_clause->tableName = strdup("myTableTwo");

    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NULL(selectResponse);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("selected column exists in multiple tables but table not specified", cmd->errMsg);
}

// JOIN WHERE
void test_select_all_join_where(void) {

    /* SELECT * FROM myTABLE JOIN myTableTwo ON myTable.id = myTableTwo.id WHERE myTable.age = 47; */

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(2);
    Table* table = make_Table("myTable", 2, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("age", TYPE_INT, sizeof(bool), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    Table* table2 = make_Table("myTableTwo", 2, 1);
    push_TableDA(tableDA, table2);

    push_ColDA(table2->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table2->schema.colDA, make_Col("surname", TYPE_VARCHAR, 64 + 1, COL_NONE));

    table2->schema.rowSize = sizeof(bool) + sizeof(int) + 65;
    table2->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // SELECT STRUCT
    cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = true;

    // JOIN
    cmd->as.select->j_clause = calloc(1, sizeof(J_Clause));
    cmd->as.select->j_clause->colA = calloc(1, sizeof(Col));
    cmd->as.select->j_clause->colB = calloc(1, sizeof(Col));
    cmd->as.select->j_clause->colA->tableName = strdup("myTable");
    cmd->as.select->j_clause->colA->name = strdup("id");
    cmd->as.select->j_clause->colB->tableName = strdup("myTableTwo");
    cmd->as.select->j_clause->colB->name = strdup("id");
    cmd->as.select->j_clause->operator = OP_EQ;
    cmd->as.select->j_clause->tableName = strdup("myTableTwo");

    // WHERE
    cmd->as.select->w_clause = calloc(1, sizeof(W_Clause));
    cmd->as.select->w_clause->col = calloc(1, sizeof(Col));
    cmd->as.select->w_clause->col->name = strdup("age");
    cmd->as.select->w_clause->col->tableName = strdup("myTable");
    cmd->as.select->w_clause->operator = OP_EQ;
    cmd->as.select->w_clause->value = strdup("47");

    // PAGE VALUES
    // TABLE 1
    ValueDA* valueDA = init_ValueDA(2);
    push_ValueDA(valueDA, make_IntValue(0));
    push_ValueDA(valueDA, make_IntValue(32));

    Row* row = make_Row(false, valueDA);

    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    table->pageDA->count++;
    serializeRowToPage(table, table->pageDA->pages[0], row);
    table->rowCount++;

    ValueDA* valueDA2 = init_ValueDA(2);
    push_ValueDA(valueDA2, make_IntValue(1));
    push_ValueDA(valueDA2, make_IntValue(47));

    Row* row2 = make_Row(false, valueDA2);

    serializeRowToPage(table, table->pageDA->pages[0], row2);
    table->rowCount++;

    // TABLE 2
    ValueDA* valueDA3 = init_ValueDA(2);
    push_ValueDA(valueDA3, make_IntValue(0));
    push_ValueDA(valueDA3, make_Value("Parkin"));

    Row* row3 = make_Row(false, valueDA3);

    table2->pageDA->pages[0] = calloc(1, sizeof(Page));
    table2->pageDA->count++;
    serializeRowToPage(table2, table2->pageDA->pages[0], row3);
    table2->rowCount++;

    ValueDA* valueDA4 = init_ValueDA(2);
    push_ValueDA(valueDA4, make_IntValue(1));
    push_ValueDA(valueDA4, make_Value("Opie"));

    Row* row4 = make_Row(false, valueDA4);

    serializeRowToPage(table2, table2->pageDA->pages[0], row4);
    table2->rowCount++;

    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NOT_NULL(selectResponse);

    RowDA* rowDA = selectResponse->rowDA;

    Row* rowZero = rowDA->rows[0];

    // id | age | id | surname
    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);
    TEST_ASSERT_EQUAL_INT(1, rowZero->valueDA->values[0]->as.intV);
    TEST_ASSERT_EQUAL_INT(47, rowZero->valueDA->values[1]->as.intV);
    TEST_ASSERT_EQUAL_INT(1, rowZero->valueDA->values[2]->as.intV);
    TEST_ASSERT_EQUAL_STRING("Opie", rowZero->valueDA->values[3]->as.strV);
}

void test_select_all_join_where_ambiguous_where_col(void) {

    /* SELECT * FROM myTABLE JOIN myTableTwo ON myTable.id = myTableTwo.id WHERE age = 47; */

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(2);
    Table* table = make_Table("myTable", 2, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("age", TYPE_INT, sizeof(bool), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int) + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    Table* table2 = make_Table("myTableTwo", 2, 1);
    push_TableDA(tableDA, table2);

    push_ColDA(table2->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table2->schema.colDA, make_Col("age", TYPE_INT, sizeof(bool), COL_NONE));

    table2->schema.rowSize = sizeof(bool) + sizeof(int) + sizeof(int);
    table2->schema.rowsPerPage = PAGE_SIZE / table2->schema.rowSize;

    // SELECT STRUCT
    cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = true;

    // JOIN
    cmd->as.select->j_clause = calloc(1, sizeof(J_Clause));
    cmd->as.select->j_clause->colA = calloc(1, sizeof(Col));
    cmd->as.select->j_clause->colB = calloc(1, sizeof(Col));
    cmd->as.select->j_clause->colA->tableName = strdup("myTable");
    cmd->as.select->j_clause->colA->name = strdup("id");
    cmd->as.select->j_clause->colB->tableName = strdup("myTableTwo");
    cmd->as.select->j_clause->colB->name = strdup("id");
    cmd->as.select->j_clause->operator = OP_EQ;
    cmd->as.select->j_clause->tableName = strdup("myTableTwo");

    // WHERE
    cmd->as.select->w_clause = calloc(1, sizeof(W_Clause));
    cmd->as.select->w_clause->col = calloc(1, sizeof(Col));
    cmd->as.select->w_clause->col->name = strdup("age");
    cmd->as.select->w_clause->operator = OP_EQ;
    cmd->as.select->w_clause->value = strdup("47");

    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NULL(selectResponse);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("where column exists in multiple tables but table not specified", cmd->errMsg);
}

// JOIN WHERE SELCOL
void test_select_two_cols_join_where(void) {

    /* SELECT firstname, isAdmin FROM myTABLE JOIN myTableTwo ON myTable.id = myTableTwo.id WHERE age = 47; */

    // TABLE + SCHEMA STRUCT
    tableDA = init_TableDA(2);
    Table* table = make_Table("myTable", 3, 1);
    push_TableDA(tableDA, table);

    push_ColDA(table->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("firstname", TYPE_VARCHAR, 64 + 1, COL_NONE));
    push_ColDA(table->schema.colDA, make_Col("age", TYPE_INT, sizeof(int), COL_NONE));

    table->schema.rowSize = sizeof(bool) + sizeof(int) + 65 + sizeof(int);
    table->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    Table* table2 = make_Table("myTableTwo", 2, 1);
    push_TableDA(tableDA, table2);

    push_ColDA(table2->schema.colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(table2->schema.colDA, make_Col("isAdmin", TYPE_BOOL, sizeof(bool), COL_NONE));

    table2->schema.rowSize = sizeof(bool) + sizeof(int) + sizeof(bool);
    table2->schema.rowsPerPage = PAGE_SIZE / table->schema.rowSize;

    // SELECT STRUCT
    cmd = makeSelectCommand("myTable");
    cmd->as.select->isSelAll = false;

    cmd->as.select->colDA = init_ColDA(2);
    push_ColDA(cmd->as.select->colDA, make_Col("firstname", TYPE_UNDEFINED, -1, COL_NONE));
    push_ColDA(cmd->as.select->colDA, make_Col("isAdmin", TYPE_UNDEFINED, -1, COL_NONE));

    // JOIN
    cmd->as.select->j_clause = calloc(1, sizeof(J_Clause));
    cmd->as.select->j_clause->colA = calloc(1, sizeof(Col));
    cmd->as.select->j_clause->colB = calloc(1, sizeof(Col));
    cmd->as.select->j_clause->colA->tableName = strdup("myTable");
    cmd->as.select->j_clause->colA->name = strdup("id");
    cmd->as.select->j_clause->colB->tableName = strdup("myTableTwo");
    cmd->as.select->j_clause->colB->name = strdup("id");
    cmd->as.select->j_clause->operator = OP_EQ;
    cmd->as.select->j_clause->tableName = strdup("myTableTwo");

    // WHERE
    cmd->as.select->w_clause = calloc(1, sizeof(W_Clause));
    cmd->as.select->w_clause->col = calloc(1, sizeof(Col));
    cmd->as.select->w_clause->col->name = strdup("age");
    cmd->as.select->w_clause->operator = OP_EQ;
    cmd->as.select->w_clause->value = strdup("47");

    // PAGE VALUES
    // TABLE 1
    ValueDA* valueDA = init_ValueDA(2);
    push_ValueDA(valueDA, make_IntValue(0));
    push_ValueDA(valueDA, make_Value("Chris"));
    push_ValueDA(valueDA, make_IntValue(40));

    Row* row = make_Row(false, valueDA);

    table->pageDA->pages[0] = calloc(1, sizeof(Page));
    table->pageDA->count++;
    serializeRowToPage(table, table->pageDA->pages[0], row);
    table->rowCount++;

    ValueDA* valueDA2 = init_ValueDA(2);
    push_ValueDA(valueDA2, make_IntValue(1));
    push_ValueDA(valueDA2, make_Value("Daniel"));
    push_ValueDA(valueDA2, make_IntValue(47));

    Row* row2 = make_Row(false, valueDA2);

    serializeRowToPage(table, table->pageDA->pages[0], row2);
    table->rowCount++;

    // TABLE 2
    ValueDA* valueDA3 = init_ValueDA(2);
    push_ValueDA(valueDA3, make_IntValue(0));
    push_ValueDA(valueDA3, make_BoolValue(false));

    Row* row3 = make_Row(false, valueDA3);

    table2->pageDA->pages[0] = calloc(1, sizeof(Page));
    table2->pageDA->count++;
    serializeRowToPage(table2, table2->pageDA->pages[0], row3);
    table2->rowCount++;

    ValueDA* valueDA4 = init_ValueDA(2);
    push_ValueDA(valueDA4, make_IntValue(1));
    push_ValueDA(valueDA4, make_BoolValue(true));

    Row* row4 = make_Row(false, valueDA4);

    serializeRowToPage(table2, table2->pageDA->pages[0], row4);
    table2->rowCount++;

    selectResponse = selectRecords(tableDA, cmd);
    TEST_ASSERT_NOT_NULL(selectResponse);

    RowDA* rowDA = selectResponse->rowDA;

    Row* rowZero = rowDA->rows[0];

    // id | firstname | age | id | isAdmin => firstname | isAdmin
    TEST_ASSERT_EQUAL_INT(false, rowZero->isDeleted);

    TEST_ASSERT_EQUAL_STRING("Daniel", rowZero->valueDA->values[0]->as.strV);
    TEST_ASSERT_EQUAL_INT(true, rowZero->valueDA->values[1]->as.boolV);
}

int main(void) {
    UNITY_BEGIN();
    // no clauses

    // * (SELALL)
    RUN_TEST(test_select_all_one_row_one_col);
    RUN_TEST(test_select_all_one_row_three_cols);
    RUN_TEST(test_select_all_three_rows_one_col);

    RUN_TEST(test_select_unknown_table);

    // SELCOL
    RUN_TEST(test_select_one_one_row_three_cols);
    RUN_TEST(test_select_two_random_order_one_row_three_cols);

    RUN_TEST(test_select_unknown_column);
    RUN_TEST(test_select_same_col_twice);

    // where clause
    RUN_TEST(test_select_all_three_rows_one_col_where_col_eq);
    RUN_TEST(test_select_all_where_col_doesnt_exist);
    RUN_TEST(test_select_all_where_col_int_value_not_int);

    // join clause
    RUN_TEST(test_select_all_join_one_row_three_col);
    RUN_TEST(test_select_join_join_table_doesnt_exist);
    RUN_TEST(test_select_join_col_type_mismatch);

    // join + selcol
    RUN_TEST(test_select_join_one_col);
    RUN_TEST(test_select_join_col_only_exists_in_wrong_table);
    RUN_TEST(test_select_join_one_col_ambiguous_sel_col);

    // join + where + selAll
    RUN_TEST(test_select_all_join_where);
    RUN_TEST(test_select_all_join_where_ambiguous_where_col);

    // join + where + selCol
    RUN_TEST(test_select_two_cols_join_where);
}
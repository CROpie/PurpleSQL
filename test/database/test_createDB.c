#include "./unity/src/unity.h"

#include "string.h"
#include "stdlib.h"

#include "database.h"

void setUp(void) {}

void tearDown(void) {}

void test_create_table_one_column(void) {

    TableDA* tableDA = init_TableDA(4);

    Command* cmd = makeCreateCommand("myTable", 1);

    // cmd cols

    push_ColDA(cmd->as.create->colDA, make_Col("id", TYPE_INT, sizeof(int), COL_AUTO_INCREMENT));

    Table* table = createTable(tableDA, cmd);

    TEST_ASSERT_EQUAL_STRING("myTable", table->name);
    TEST_ASSERT_EQUAL_INT(0, table->rowCount);
    TEST_ASSERT_EQUAL_INT(0, table->pageDA->count);

    TableSchema schema = table->schema;
    TEST_ASSERT_EQUAL_STRING("id", schema.colDA->cols[0]->name);
    TEST_ASSERT_EQUAL_INT(TYPE_INT, schema.colDA->cols[0]->type);
    TEST_ASSERT_EQUAL_INT(true, schema.colDA->cols[0]->attr[COL_AUTO_INCREMENT]);

    TEST_ASSERT_EQUAL_INT_MESSAGE(5, schema.rowSize, "row size");
    TEST_ASSERT_EQUAL_INT_MESSAGE(819, schema.rowsPerPage, "rows per page");

   free_TableDA(tableDA);
   free_Command(cmd);
}

void test_create_table_three_columns(void) {

    TableDA* tableDA = init_TableDA(4);

    Command* cmd = makeCreateCommand("myTable", 3);

    // cmd cols
    push_ColDA(cmd->as.create->colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));
    push_ColDA(cmd->as.create->colDA, make_Col("username", TYPE_VARCHAR, 64 + 1, COL_NONE));
    push_ColDA(cmd->as.create->colDA, make_Col("isAdmin", TYPE_BOOL, sizeof(bool), COL_NONE));

    Table* table = createTable(tableDA, cmd);

    TEST_ASSERT_EQUAL_STRING("myTable", table->name);
    TEST_ASSERT_EQUAL_INT(0, table->rowCount);
    TEST_ASSERT_EQUAL_INT(0, table->pageDA->count);

    TableSchema schema = table->schema;
    TEST_ASSERT_EQUAL_STRING("id", schema.colDA->cols[0]->name);
    TEST_ASSERT_EQUAL_INT(TYPE_INT, schema.colDA->cols[0]->type);

    TEST_ASSERT_EQUAL_STRING("username", schema.colDA->cols[1]->name);
    TEST_ASSERT_EQUAL_INT(TYPE_VARCHAR, schema.colDA->cols[1]->type);

    TEST_ASSERT_EQUAL_STRING("isAdmin", schema.colDA->cols[2]->name);
    TEST_ASSERT_EQUAL_INT(TYPE_BOOL, schema.colDA->cols[2]->type);

    TEST_ASSERT_EQUAL_INT_MESSAGE(71, schema.rowSize, "row size");
    TEST_ASSERT_EQUAL_INT_MESSAGE(57, schema.rowsPerPage, "rows per page");
    
    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_create_table_duplicate_tablename(void) {

    TableDA* tableDA = init_TableDA(4);
    push_TableDA(tableDA, make_Table("myTable", 4, 1));

    Command* cmd = makeCreateCommand("myTable", 1);

    // cmd cols
    push_ColDA(cmd->as.create->colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    Table* table = createTable(tableDA, cmd);

    TEST_ASSERT_NULL(table);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("table already exists", cmd->errMsg);
    
    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_create_table_tablename_too_long(void) {

    TableDA* tableDA = init_TableDA(4);

    Command* cmd = makeCreateCommand("myTableNameIsReallyLooooooooooooooooooooooooooooooooooooooooong", 1);

    // cmd cols
    push_ColDA(cmd->as.create->colDA, make_Col("id", TYPE_INT, sizeof(int), COL_NONE));

    Table* table = createTable(tableDA, cmd);

    TEST_ASSERT_NULL(table);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("table name is too long", cmd->errMsg);
    
    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_create_table_columnname_too_long(void) {

    TableDA* tableDA = init_TableDA(4);

    Command* cmd = makeCreateCommand("myTable", 1);

    // cmd cols
    push_ColDA(cmd->as.create->colDA, make_Col("myColNameIsReallyLooooooooooooooooooong", TYPE_INT, sizeof(int), COL_NONE));

    Table* table = createTable(tableDA, cmd);

    TEST_ASSERT_NULL(table);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("column name is too long", cmd->errMsg);
    
    free_TableDA(tableDA);
    free_Command(cmd);
}

void test_create_table_autoincrement_not_int(void) {

    TableDA* tableDA = init_TableDA(4);

    Command* cmd = makeCreateCommand("myTable", 1);

    // cmd cols

    push_ColDA(cmd->as.create->colDA, make_Col("username", TYPE_VARCHAR, 64 + 1, COL_AUTO_INCREMENT));

    Table* table = createTable(tableDA, cmd);

    TEST_ASSERT_NULL(table);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("invalid data type for auto_increment", cmd->errMsg);

   free_TableDA(tableDA);
   free_Command(cmd);
}

/* DROP */
// Need to update these after deciding if all persistence operations are outside of DB
// void test_drop_from_list_of_one(void) {

//     // TABLE + SCHEMA STRUCT
//     TableDA* tableDA = initTable_DA(4);
//     Table* table = makeTable("myTable");
//     pushTable_DA(tableDA, table);

//     Command* command = calloc(1, sizeof(Command));
//     command->type = CMD_DROP;
//     command->tableName = strdup("myTable");

//     TableDA* newTableDA = dropTable(tableDA, command);
//     TEST_ASSERT_EQUAL_INT(0, newTableDA->count);
// }

// void test_drop_from_list_of_three(void) {

//     // TABLE + SCHEMA STRUCT
//     TableDA* tableDA = initTable_DA(4);
//     Table* tableZero = makeTable("myTableZero");
//     pushTable_DA(tableDA, tableZero);

//     Table* tableOne = makeTable("myTableOne");
//     pushTable_DA(tableDA, tableOne);

//     Table* tableTwo = makeTable("myTableTwo");
//     pushTable_DA(tableDA, tableTwo);

//     Command* command = calloc(1, sizeof(Command));
//     command->type = CMD_DROP;
//     command->tableName = strdup("myTableOne");

//     TEST_ASSERT_EQUAL_INT(3, tableDA->count);

//     TableDA* newTableDA = dropTable(tableDA, command);

//     TEST_ASSERT_EQUAL_INT(2, newTableDA->count);
//     TEST_ASSERT_EQUAL_STRING("myTableZero", newTableDA->tables[0]->name);
//     TEST_ASSERT_EQUAL_STRING("myTableTwo", newTableDA->tables[1]->name);
// }

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_create_table_one_column);
    RUN_TEST(test_create_table_three_columns);

    RUN_TEST(test_create_table_duplicate_tablename);
    RUN_TEST(test_create_table_tablename_too_long);
    RUN_TEST(test_create_table_columnname_too_long);
    RUN_TEST(test_create_table_autoincrement_not_int);


    /* DROP */
    // RUN_TEST(test_drop_from_list_of_one);
    // RUN_TEST(test_drop_from_list_of_three);

}
#include "./unity/src/unity.h"

#include "string.h"
#include "stdlib.h"

#include "database.h"

void setUp(void) {}

void tearDown(void) {}

void test_create_table_one_column(void) {

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_CREATE;
    cmd->tableName = strdup("myTable");
    cmd->as.create = calloc(1, sizeof(C_Cmd));

    cmd->as.create->colDA = initC_Col_DA(4);

    C_Col col;
    col.colName = strdup("id");
    col.colType = TYPE_INT;

    pushC_Col_DA(cmd->as.create->colDA, col);

    TableDA* tableDA = initTable_DA(4);

    Table* table = createTable(tableDA, cmd);

    TEST_ASSERT_EQUAL_STRING("myTable", table->name);
    TEST_ASSERT_EQUAL_INT(0, table->rowCount);
    TEST_ASSERT_EQUAL_INT(0, table->pageDA->count);

    TableSchema schema = table->schema;
    TEST_ASSERT_EQUAL_STRING("id", schema.colDefs[0].name);
    TEST_ASSERT_EQUAL_INT(TYPE_INT, schema.colDefs[0].type);

    TEST_ASSERT_EQUAL_INT(5, schema.rowSize);
    TEST_ASSERT_EQUAL_INT(819, schema.rowsPerPage);

    freeCommand(cmd);
}

void test_create_table_three_columns(void) {

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_CREATE;
    cmd->tableName = strdup("myTable");
    cmd->as.create = calloc(1, sizeof(C_Cmd));

    cmd->as.create->colDA = initC_Col_DA(4);

    C_Col id;
    id.colName = strdup("id");
    id.colType = TYPE_INT;

    C_Col username;
    username.colName = strdup("username");
    username.colType = TYPE_VARCHAR;

    C_Col isAdmin;
    isAdmin.colName = strdup("isAdmin");
    isAdmin.colType = TYPE_BOOL;

    pushC_Col_DA(cmd->as.create->colDA, id);
    pushC_Col_DA(cmd->as.create->colDA, username);
    pushC_Col_DA(cmd->as.create->colDA, isAdmin);

    TableDA* tableDA = initTable_DA(4);

    Table* table = createTable(tableDA, cmd);

    TEST_ASSERT_EQUAL_STRING("myTable", table->name);
    TEST_ASSERT_EQUAL_INT(0, table->rowCount);
    TEST_ASSERT_EQUAL_INT(0, table->pageDA->count);

    TableSchema schema = table->schema;
    TEST_ASSERT_EQUAL_STRING("id", schema.colDefs[0].name);
    TEST_ASSERT_EQUAL_INT(TYPE_INT, schema.colDefs[0].type);

    TEST_ASSERT_EQUAL_STRING("username", schema.colDefs[1].name);
    TEST_ASSERT_EQUAL_INT(TYPE_VARCHAR, schema.colDefs[1].type);

    TEST_ASSERT_EQUAL_STRING("isAdmin", schema.colDefs[2].name);
    TEST_ASSERT_EQUAL_INT(TYPE_BOOL, schema.colDefs[2].type);

    TEST_ASSERT_EQUAL_INT(134, schema.rowSize);
    TEST_ASSERT_EQUAL_INT(30, schema.rowsPerPage);
    
    freeCommand(cmd);
}

void test_create_table_duplicate_tablename(void) {

    TableDA* tableDA = initTable_DA(4);
    Table* dupeTable = makeTable("myTable");
    pushTable_DA(tableDA, dupeTable);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_CREATE;
    cmd->tableName = strdup("myTable");
    cmd->as.create = calloc(1, sizeof(C_Cmd));

    cmd->as.create->colDA = initC_Col_DA(4);

    C_Col col;
    col.colName = strdup("id");
    col.colType = TYPE_INT;

    pushC_Col_DA(cmd->as.create->colDA, col);

    Table* table = createTable(tableDA, cmd);

    TEST_ASSERT_NULL(table);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("table already exists", cmd->errMsg);
    
    freeCommand(cmd);
}

void test_create_table_tablename_too_long(void) {

    TableDA* tableDA = initTable_DA(4);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_CREATE;
    cmd->tableName = strdup("myTableNameIsReallyLooooooooooooooooooooooooooooooooooooooooong");
    cmd->as.create = calloc(1, sizeof(C_Cmd));

    cmd->as.create->colDA = initC_Col_DA(4);

    C_Col col;
    col.colName = strdup("id");
    col.colType = TYPE_INT;

    pushC_Col_DA(cmd->as.create->colDA, col);

    Table* table = createTable(tableDA, cmd);

    TEST_ASSERT_NULL(table);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("table name is too long", cmd->errMsg);
    
    freeCommand(cmd);
}

void test_create_table_columnname_too_long(void) {

    TableDA* tableDA = initTable_DA(4);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_CREATE;
    cmd->tableName = strdup("myTable");
    cmd->as.create = calloc(1, sizeof(C_Cmd));

    cmd->as.create->colDA = initC_Col_DA(4);

    C_Col col;
    col.colName = strdup("myColNameIsReallyLooooooooooooooooooong");
    col.colType = TYPE_INT;

    pushC_Col_DA(cmd->as.create->colDA, col);

    Table* table = createTable(tableDA, cmd);

    TEST_ASSERT_NULL(table);
    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("column name is too long", cmd->errMsg);
    
    freeCommand(cmd);
}

/* DROP */
// Need to update these after deciding if all persistence operations are outside of DB
void test_drop_from_list_of_one(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = initTable_DA(4);
    Table* table = makeTable("myTable");
    pushTable_DA(tableDA, table);

    Command* command = calloc(1, sizeof(Command));
    command->type = CMD_DROP;
    command->tableName = strdup("myTable");

    TableDA* newTableDA = dropTable(tableDA, command);
    TEST_ASSERT_EQUAL_INT(0, newTableDA->count);
}

void test_drop_from_list_of_three(void) {

    // TABLE + SCHEMA STRUCT
    TableDA* tableDA = initTable_DA(4);
    Table* tableZero = makeTable("myTableZero");
    pushTable_DA(tableDA, tableZero);

    Table* tableOne = makeTable("myTableOne");
    pushTable_DA(tableDA, tableOne);

    Table* tableTwo = makeTable("myTableTwo");
    pushTable_DA(tableDA, tableTwo);

    Command* command = calloc(1, sizeof(Command));
    command->type = CMD_DROP;
    command->tableName = strdup("myTableOne");

    TEST_ASSERT_EQUAL_INT(3, tableDA->count);

    TableDA* newTableDA = dropTable(tableDA, command);

    TEST_ASSERT_EQUAL_INT(2, newTableDA->count);
    TEST_ASSERT_EQUAL_STRING("myTableZero", newTableDA->tables[0]->name);
    TEST_ASSERT_EQUAL_STRING("myTableTwo", newTableDA->tables[1]->name);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_create_table_one_column);
    RUN_TEST(test_create_table_three_columns);

    RUN_TEST(test_create_table_duplicate_tablename);
    RUN_TEST(test_create_table_tablename_too_long);
    RUN_TEST(test_create_table_columnname_too_long);

    /* DROP */
    // RUN_TEST(test_drop_from_list_of_one);
    // RUN_TEST(test_drop_from_list_of_three);

}
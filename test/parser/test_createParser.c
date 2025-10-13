#include "./unity/src/unity.h"

#include "string.h"
#include "stdlib.h"

#include "tokenizer.h"
#include "parser.h"

void setUp(void) {}

void tearDown(void) {}

void test_cmd_parse_one_simple_column(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"CREATE", "TABLE", "myTable", "id INT"};

    testPushToks(arr, toks, 4);

    Command* cmd = malloc(sizeof(Command));
    cmd->type = CMD_CREATE;

    createTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_CREATE, cmd->type);
    TEST_ASSERT_EQUAL_STRING("myTable", cmd->tableName);
    TEST_ASSERT_EQUAL_STRING("id", cmd->as.create->colDA->cols[0]->name);
    TEST_ASSERT_EQUAL_INT(TYPE_INT, cmd->as.create->colDA->cols[0]->type);
    
    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_3_different_columns(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"CREATE", "TABLE", "myTable", "id INT AUTO_INCREMENT UNIQUE,isDeleted BOOL,message VARCHAR(255)"};

    testPushToks(arr, toks, 4);

    Command* cmd = malloc(sizeof(Command));
    cmd->type = CMD_CREATE;

    createTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_CREATE, cmd->type);
    TEST_ASSERT_EQUAL_STRING("myTable", cmd->tableName);
    
    Col* col0 = cmd->as.create->colDA->cols[0];
    TEST_ASSERT_EQUAL_STRING("id", col0->name);
    TEST_ASSERT_EQUAL_INT(TYPE_INT, col0->type);
    TEST_ASSERT_EQUAL_INT(sizeof(int), col0->length);
    // TEST_ASSERT_EQUAL_INT(COL_AUTO_INCREMENT, col0.colAttrDA->colAttrs[0]);
    // TEST_ASSERT_EQUAL_INT(COL_UNIQUE, col0.colAttrDA->colAttrs[1]);

    Col* col1 = cmd->as.create->colDA->cols[1];
    TEST_ASSERT_EQUAL_STRING("isDeleted", col1->name);
    TEST_ASSERT_EQUAL_INT(TYPE_BOOL, col1->type);
    TEST_ASSERT_EQUAL_INT(sizeof(bool), col1->length);

    Col* col2 = cmd->as.create->colDA->cols[2];
    TEST_ASSERT_EQUAL_STRING("message", col2->name);
    TEST_ASSERT_EQUAL_INT(TYPE_VARCHAR, col2->type);
    TEST_ASSERT_EQUAL_INT(255 + 1, col2->length);

    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_unknown_col_type(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"CREATE", "TABLE", "myTable", "id PURPLE"};

    testPushToks(arr, toks, 4);

    Command* cmd = malloc(sizeof(Command));
    cmd->type = CMD_CREATE;

    createTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("Unknown column type entered", cmd->errMsg);

    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_unknown_col_attr(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"CREATE", "TABLE", "myTable", "id INT TOMATO"};

    testPushToks(arr, toks, 4);

    Command* cmd = malloc(sizeof(Command));
    cmd->type = CMD_CREATE;

    createTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("Unknown column attribute entered", cmd->errMsg);
    
    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_no_table(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"CREATE", "CHAIR", "myTable", "id INT"};

    testPushToks(arr, toks, 4);

    Command* cmd = malloc(sizeof(Command));
    cmd->type = CMD_CREATE;

    createTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("Syntax error", cmd->errMsg);
    
    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_no_tablename(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"CREATE", "TABLE"};

    testPushToks(arr, toks, 2);

    Command* cmd = malloc(sizeof(Command));
    cmd->type = CMD_CREATE;

    createTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("No table name entered", cmd->errMsg);
    
    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_no_col_definition(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"CREATE", "TABLE", "myTable"};

    testPushToks(arr, toks, 3);

    Command* cmd = malloc(sizeof(Command));
    cmd->type = CMD_CREATE;

    createTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("No column definitions entered", cmd->errMsg);
    
    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_no_coltype(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"CREATE", "TABLE", "myTable", "id"};

    testPushToks(arr, toks, 4);

    Command* cmd = malloc(sizeof(Command));
    cmd->type = CMD_CREATE;

    createTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("No column type entered", cmd->errMsg);
    
    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_no_coltype_second_col(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"CREATE", "TABLE", "myTable", "id INT, message"};

    testPushToks(arr, toks, 4);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_CREATE;

    createTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("No column type entered", cmd->errMsg);
    
    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_no_parent_parens(void) {

    TokenArray* arr = initTokenArray(6);
    const char* toks[] = {"CREATE", "TABLE", "myTable", "id", "INT"};

    testPushToks(arr, toks, 5);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_CREATE;

    createTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("No column type entered", cmd->errMsg);
    
    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_invalid_varchar_value(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"CREATE", "TABLE", "myTable", "username VARCHAR(one)"};

    testPushToks(arr, toks, 4);

    Command* cmd = malloc(sizeof(Command));
    cmd->type = CMD_CREATE;

    createTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("Syntax error in VARCHAR", cmd->errMsg);
    
    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_no_varchar_value(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"CREATE", "TABLE", "myTable", "username VARCHAR"};

    testPushToks(arr, toks, 4);

    Command* cmd = malloc(sizeof(Command));
    cmd->type = CMD_CREATE;

    createTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("Syntax error in VARCHAR", cmd->errMsg);
    
    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_no_varchar_value_in_parens(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"CREATE", "TABLE", "myTable", "username VARCHAR()"};

    testPushToks(arr, toks, 4);

    Command* cmd = malloc(sizeof(Command));
    cmd->type = CMD_CREATE;

    createTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("Syntax error in VARCHAR", cmd->errMsg);
    
    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_negative_varchar_value(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"CREATE", "TABLE", "myTable", "username VARCHAR(-47)"};

    testPushToks(arr, toks, 4);

    Command* cmd = malloc(sizeof(Command));
    cmd->type = CMD_CREATE;

    createTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("Syntax error in VARCHAR", cmd->errMsg);
    
    freeTokenArray(arr);
    free_Command(cmd);
}

void test_drop_parse(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"DROP", "TABLE", "myTable"};

    testPushToks(arr, toks, 3);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_DROP;

    dropTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_DROP, cmd->type);
    TEST_ASSERT_EQUAL_STRING("myTable", cmd->tableName);
    
    freeTokenArray(arr);
    free_Command(cmd);
}

void test_drop_parse_no_table_keyword(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"DROP", "CHAIR"};

    testPushToks(arr, toks, 2);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_DROP;

    dropTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("Syntax error", cmd->errMsg);
    
    freeTokenArray(arr);
    free_Command(cmd);
}

void test_drop_parse_no_tablename(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"DROP", "TABLE"};

    testPushToks(arr, toks, 2);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_DROP;

    dropTableAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("No table name entered", cmd->errMsg);
    
    freeTokenArray(arr);
    free_Command(cmd);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_cmd_parse_one_simple_column);
    RUN_TEST(test_cmd_parse_3_different_columns);

    RUN_TEST(test_cmd_parse_unknown_col_type);
    RUN_TEST(test_cmd_parse_unknown_col_attr);

    RUN_TEST(test_cmd_parse_no_table);
    RUN_TEST(test_cmd_parse_no_tablename);
    RUN_TEST(test_cmd_parse_no_col_definition);
    RUN_TEST(test_cmd_parse_no_coltype);
    RUN_TEST(test_cmd_parse_no_coltype_second_col);

    RUN_TEST(test_cmd_parse_no_parent_parens);

    RUN_TEST(test_cmd_parse_invalid_varchar_value);
    RUN_TEST(test_cmd_parse_no_varchar_value);
    RUN_TEST(test_cmd_parse_no_varchar_value_in_parens);
    RUN_TEST(test_cmd_parse_negative_varchar_value);

    // DROP
    RUN_TEST(test_drop_parse);
    RUN_TEST(test_drop_parse_no_table_keyword);
    RUN_TEST(test_drop_parse_no_tablename);
}
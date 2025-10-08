#include "./unity/src/unity.h"

#include "string.h"
#include "stdlib.h"

#include "tokenizer.h"
#include "parser.h"

void setUp(void) {}

void tearDown(void) {}

void test_cmd_parse_one_column(void) {

    TokenArray* arr = initTokenArray(8);
    const char* toks[] = {"INSERT", "INTO", "myTable", "id, message", "VALUES", "1, 'hello'"};

    testPushToks(arr, toks, 6);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_INSERT;

    insertIntoAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_INSERT, cmd->type);
    TEST_ASSERT_EQUAL_STRING("myTable", cmd->tableName);
    TEST_ASSERT_EQUAL_STRING("id", cmd->as.insert->colDA->cols[0]);
    TEST_ASSERT_EQUAL_STRING("message", cmd->as.insert->colDA->cols[1]);
    TEST_ASSERT_EQUAL_STRING("1", cmd->as.insert->rowsDA->rows[0].valuesDA->values[0]);
    TEST_ASSERT_EQUAL_STRING("hello", cmd->as.insert->rowsDA->rows[0].valuesDA->values[1]);
    
    freeTokenArray(arr);
    freeCommand(cmd);
}

void test_cmd_parse_two_columns(void) {

    TokenArray* arr = initTokenArray(8);
    const char* toks[] = {"INSERT", "INTO", "myTable", "id, message", "VALUES", "1, 'hello'", "2, 'goodbye'"};

    testPushToks(arr, toks, 7);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_INSERT;

    insertIntoAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_INSERT, cmd->type);
    TEST_ASSERT_EQUAL_STRING("myTable", cmd->tableName);
    TEST_ASSERT_EQUAL_STRING("id", cmd->as.insert->colDA->cols[0]);
    TEST_ASSERT_EQUAL_STRING("message", cmd->as.insert->colDA->cols[1]);
    TEST_ASSERT_EQUAL_STRING("1", cmd->as.insert->rowsDA->rows[0].valuesDA->values[0]);
    TEST_ASSERT_EQUAL_STRING("hello", cmd->as.insert->rowsDA->rows[0].valuesDA->values[1]);

    TEST_ASSERT_EQUAL_STRING("2", cmd->as.insert->rowsDA->rows[1].valuesDA->values[0]);
    TEST_ASSERT_EQUAL_STRING("goodbye", cmd->as.insert->rowsDA->rows[1].valuesDA->values[1]);
    
    freeTokenArray(arr);
    freeCommand(cmd);
}

void test_cmd_parse_missing_rows(void) {

    TokenArray* arr = initTokenArray(8);
    const char* toks[] = {"INSERT", "INTO", "myTable", "id, message", "VALUES"};

    testPushToks(arr, toks, 5);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_INSERT;

    insertIntoAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("No rows entered", cmd->errMsg);
    
    freeTokenArray(arr);
    freeCommand(cmd);
}

void test_cmd_parse_missing_values_keyword(void) {

    TokenArray* arr = initTokenArray(8);
    const char* toks[] = {"INSERT", "INTO", "myTable", "id, message"};

    testPushToks(arr, toks, 4);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_INSERT;

    insertIntoAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("Syntax error", cmd->errMsg);
    
    freeTokenArray(arr);
    freeCommand(cmd);
}

void test_cmd_parse_missing_cols(void) {

    TokenArray* arr = initTokenArray(8);
    const char* toks[] = {"INSERT", "INTO", "myTable"};

    testPushToks(arr, toks, 3);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_INSERT;

    insertIntoAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("No column names entered", cmd->errMsg);
    
    freeTokenArray(arr);
    freeCommand(cmd);
}

void test_cmd_parse_missing_tablename(void) {

    TokenArray* arr = initTokenArray(8);
    const char* toks[] = {"INSERT", "INTO"};

    testPushToks(arr, toks, 2);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_INSERT;

    insertIntoAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("No table name entered", cmd->errMsg);
    
    freeTokenArray(arr);
    freeCommand(cmd);
}

void test_cmd_parse_missing_col_parens(void) {

    TokenArray* arr = initTokenArray(8);
    const char* toks[] = {"INSERT", "INTO", "myTable", "id", "message", "VALUES"};

    testPushToks(arr, toks, 6);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_INSERT;

    insertIntoAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("Syntax error", cmd->errMsg);
    
    freeTokenArray(arr);
    freeCommand(cmd);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_cmd_parse_one_column);
    RUN_TEST(test_cmd_parse_two_columns);

    RUN_TEST(test_cmd_parse_missing_rows);
    RUN_TEST(test_cmd_parse_missing_values_keyword);
    RUN_TEST(test_cmd_parse_missing_cols);
    RUN_TEST(test_cmd_parse_missing_tablename);

    RUN_TEST(test_cmd_parse_missing_col_parens);

}
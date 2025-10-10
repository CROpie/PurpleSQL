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

    ColDA* colDA = cmd->as.insert->colDA;
    ValueDA* valueDA = cmd->as.insert->rowsDA->rows[0]->valueDA;

    TEST_ASSERT_EQUAL_INT(CMD_INSERT, cmd->type);
    TEST_ASSERT_EQUAL_STRING("myTable", cmd->tableName);
    TEST_ASSERT_EQUAL_STRING("id", colDA->cols[0]->name);
    TEST_ASSERT_EQUAL_STRING("message", colDA->cols[1]->name);
    TEST_ASSERT_EQUAL_STRING("1", valueDA->values[0]->as.strV);
    TEST_ASSERT_EQUAL_STRING("hello", valueDA->values[1]->as.strV);
    
    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_two_columns(void) {

    TokenArray* arr = initTokenArray(8);
    const char* toks[] = {"INSERT", "INTO", "myTable", "id, message", "VALUES", "1, 'hello'", "2, 'goodbye'"};

    testPushToks(arr, toks, 7);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_INSERT;

    insertIntoAlgo(arr, cmd);

    ColDA* colDA = cmd->as.insert->colDA;
    ValueDA* valueDA0 = cmd->as.insert->rowsDA->rows[0]->valueDA;
    ValueDA* valueDA1 = cmd->as.insert->rowsDA->rows[1]->valueDA;

    TEST_ASSERT_EQUAL_INT(CMD_INSERT, cmd->type);
    TEST_ASSERT_EQUAL_STRING("myTable", cmd->tableName);
    TEST_ASSERT_EQUAL_STRING("id", colDA->cols[0]->name);
    TEST_ASSERT_EQUAL_STRING("message", colDA->cols[1]->name);

    TEST_ASSERT_EQUAL_STRING("1", valueDA0->values[0]->as.strV);
    TEST_ASSERT_EQUAL_STRING("hello", valueDA0->values[1]->as.strV);
    TEST_ASSERT_EQUAL_STRING("2", valueDA1->values[0]->as.strV);
    TEST_ASSERT_EQUAL_STRING("goodbye", valueDA1->values[1]->as.strV);
    
    freeTokenArray(arr);
    free_Command(cmd);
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
    free_Command(cmd);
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
    free_Command(cmd);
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
    free_Command(cmd);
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
    free_Command(cmd);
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
    free_Command(cmd);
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
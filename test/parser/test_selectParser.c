#include "./unity/src/unity.h"

#include "string.h"
#include "stdlib.h"

#include "tokenizer.h"
#include "parser.h"

void setUp(void) {}

void tearDown(void) {}

void test_cmd_parse_select_all(void) {

    TokenArray* arr = initTokenArray(4);
    const char* toks[] = {"SELECT", "*", "FROM", "myTable"};

    testPushToks(arr, toks, 4);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_SELECT;

    selectWhereAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_SELECT, cmd->type);
    TEST_ASSERT_EQUAL_INT(true, cmd->as.select->isSelAll);
    TEST_ASSERT_EQUAL_STRING("myTable", cmd->tableName);
    TEST_ASSERT_NULL(cmd->as.select->w_clause);

    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_select_specific(void) {

    TokenArray* arr = initTokenArray(8);
    const char* toks[] = {"SELECT", "id", ",", "message", "FROM", "myTable"};

    testPushToks(arr, toks, 6);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_SELECT;

    selectWhereAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_SELECT, cmd->type);
    TEST_ASSERT_EQUAL_INT(false, cmd->as.select->isSelAll);
    TEST_ASSERT_EQUAL_STRING("id", cmd->as.select->colDA->cols[0]->name);
    TEST_ASSERT_EQUAL_STRING("message", cmd->as.select->colDA->cols[1]->name);
    TEST_ASSERT_EQUAL_STRING("myTable", cmd->tableName);
    TEST_ASSERT_NULL(cmd->as.select->w_clause);

    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_select_all_where_eq(void) {

    TokenArray* arr = initTokenArray(8);
    const char* toks[] = {"SELECT", "*", "FROM", "myTable", "WHERE", "id", "=", "47"};

    testPushToks(arr, toks, 8);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_SELECT;

    selectWhereAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_SELECT, cmd->type);
    TEST_ASSERT_EQUAL_INT(true, cmd->as.select->isSelAll);
    TEST_ASSERT_EQUAL_STRING("myTable", cmd->tableName);

    TEST_ASSERT_NOT_NULL(cmd->as.select->w_clause);
    TEST_ASSERT_EQUAL_STRING("id", cmd->as.select->w_clause->colName);
    TEST_ASSERT_EQUAL_INT(OP_EQ, cmd->as.select->w_clause->operator);
    TEST_ASSERT_EQUAL_STRING("47", cmd->as.select->w_clause->value);

    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_select_specific_where_eq(void) {

    TokenArray* arr = initTokenArray(12);
    const char* toks[] = {"SELECT", "id", ",", "message", "FROM", "myTable", "WHERE", "id", "=", "47"};

    testPushToks(arr, toks, 10);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_SELECT;

    selectWhereAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_SELECT, cmd->type);
    TEST_ASSERT_EQUAL_INT(false, cmd->as.select->isSelAll);
    TEST_ASSERT_EQUAL_STRING("id", cmd->as.select->colDA->cols[0]->name);
    TEST_ASSERT_EQUAL_STRING("message", cmd->as.select->colDA->cols[1]->name);
    TEST_ASSERT_EQUAL_STRING("myTable", cmd->tableName);
    TEST_ASSERT_NOT_NULL(cmd->as.select->w_clause);
    TEST_ASSERT_EQUAL_STRING("id", cmd->as.select->w_clause->colName);
    TEST_ASSERT_EQUAL_INT(OP_EQ, cmd->as.select->w_clause->operator);
    TEST_ASSERT_EQUAL_STRING("47", cmd->as.select->w_clause->value);

    freeTokenArray(arr);
    free_Command(cmd);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_cmd_parse_select_all);
    RUN_TEST(test_cmd_parse_select_specific);

    RUN_TEST(test_cmd_parse_select_all_where_eq);
    RUN_TEST(test_cmd_parse_select_specific_where_eq);
}
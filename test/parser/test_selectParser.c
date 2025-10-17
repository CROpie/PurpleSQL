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
    TEST_ASSERT_EQUAL_STRING("id", cmd->as.select->w_clause->col->name);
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
    TEST_ASSERT_EQUAL_STRING("id", cmd->as.select->w_clause->col->name);
    TEST_ASSERT_EQUAL_INT(OP_EQ, cmd->as.select->w_clause->operator);
    TEST_ASSERT_EQUAL_STRING("47", cmd->as.select->w_clause->value);

    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_select_join(void) {

    TokenArray* arr = initTokenArray(12);
    const char* toks[] = {"SELECT", "*", "FROM", "tableOne", "JOIN", "tableTwo", "ON", "tableOne.id", "=", "tableTwo.id"};

    testPushToks(arr, toks, 10);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_SELECT;

    selectWhereAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_STRING("tableOne", cmd->tableName);
    TEST_ASSERT_EQUAL_INT(CMD_SELECT, cmd->type);

    S_Cmd* scmd = cmd->as.select;
    TEST_ASSERT_EQUAL_INT(true, scmd->isSelAll);

    TEST_ASSERT_NOT_NULL(scmd->j_clause);

    J_Clause* j_clause = scmd->j_clause;
    TEST_ASSERT_EQUAL_STRING("tableTwo", j_clause->tableName);
    TEST_ASSERT_EQUAL_INT(OP_EQ, j_clause->operator);

    Col* colA = j_clause->colA;
    TEST_ASSERT_EQUAL_STRING("tableOne", colA->tableName);
    TEST_ASSERT_EQUAL_STRING("id", colA->name);

    Col* colB = j_clause->colB;
    TEST_ASSERT_EQUAL_STRING("tableTwo", colB->tableName);
    TEST_ASSERT_EQUAL_STRING("id", colB->name);

    freeTokenArray(arr);
    free_Command(cmd);
}

// JOIN Unhappy Path
void test_cmd_parse_select_join_not_enough_values(void) {

    TokenArray* arr = initTokenArray(12);
    const char* toks[] = {"SELECT", "*", "FROM", "tableOne", "JOIN"};

    testPushToks(arr, toks, 5);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_SELECT;

    selectWhereAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("Syntax error in JOIN", cmd->errMsg);

    freeTokenArray(arr);
    free_Command(cmd);
}

void test_cmd_parse_select_join_missing_on(void) {

    TokenArray* arr = initTokenArray(12);
    const char* toks[] = {"SELECT", "*", "FROM", "tableOne", "JOIN", "tableTwo", "tableOne.id", "=", "tableTwo.id", "WHERE"};

    testPushToks(arr, toks, 10);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_SELECT;

    selectWhereAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("Syntax error", cmd->errMsg);

    freeTokenArray(arr);
    free_Command(cmd);
}

// not an error
void test_cmd_parse_select_join_missing_dot_tableone(void) {

    TokenArray* arr = initTokenArray(12);
    const char* toks[] = {"SELECT", "*", "FROM", "tableOne", "JOIN", "tableTwo", "ON", "id", "=", "tableTwo.id"};

    testPushToks(arr, toks, 10);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_SELECT;

    selectWhereAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("Syntax error: first JOIN column missing dot", cmd->errMsg);

    freeTokenArray(arr);
    free_Command(cmd);
}

// not an error
void test_cmd_parse_select_join_missing_dot_tabletwo(void) {

    TokenArray* arr = initTokenArray(12);
    const char* toks[] = {"SELECT", "*", "FROM", "tableOne", "JOIN", "tableTwo", "ON", "tableOne.id", "=", "id"};

    testPushToks(arr, toks, 10);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_SELECT;

    selectWhereAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("Syntax error: second JOIN column missing dot", cmd->errMsg);

    freeTokenArray(arr);
    free_Command(cmd);
}


void test_cmd_parse_select_join_unknown_operator(void) {

    TokenArray* arr = initTokenArray(12);
    const char* toks[] = {"SELECT", "*", "FROM", "tableOne", "JOIN", "tableTwo", "ON", "tableOne.id", "?", "tableTwo.id"};

    testPushToks(arr, toks, 10);

    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_SELECT;

    selectWhereAlgo(arr, cmd);

    TEST_ASSERT_EQUAL_INT(CMD_ERROR, cmd->type);
    TEST_ASSERT_EQUAL_STRING("Syntax error in JOIN operator", cmd->errMsg);

    freeTokenArray(arr);
    free_Command(cmd);
}

int main(void) {
    UNITY_BEGIN();
    // no clauses
    RUN_TEST(test_cmd_parse_select_all);
    RUN_TEST(test_cmd_parse_select_specific);

    // where clause
    RUN_TEST(test_cmd_parse_select_all_where_eq);
    RUN_TEST(test_cmd_parse_select_specific_where_eq);

    // join clause
        // happy
        RUN_TEST(test_cmd_parse_select_join);

        // unhappy
        RUN_TEST(test_cmd_parse_select_join_not_enough_values);
        RUN_TEST(test_cmd_parse_select_join_missing_on);
        // RUN_TEST(test_cmd_parse_select_join_missing_dot_tableone);
        // RUN_TEST(test_cmd_parse_select_join_missing_dot_tabletwo);
        RUN_TEST(test_cmd_parse_select_join_unknown_operator);

    // join + where clause
}
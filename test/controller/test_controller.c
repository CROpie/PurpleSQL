#include "./unity/src/unity.h"

#include <string.h>
#include <stdlib.h>

#include "controller.h"

#define DB_NAME "ctrlTest"

void assert_json(char* json, char* key, char* value) {
    char pattern[256] = {0};
    int n= snprintf(pattern, sizeof(pattern), "\"%s\":%s", key, value);
    TEST_ASSERT_TRUE_MESSAGE(n < sizeof(pattern), "pattern overflow");
    TEST_ASSERT_TRUE_MESSAGE(strstr(json, pattern) != NULL, pattern);
}

void assert_false_json(char* json, char* key, char* value) {
    char pattern[256] = {0};
    int n= snprintf(pattern, sizeof(pattern), "\"%s\":%s", key, value);
    TEST_ASSERT_TRUE_MESSAGE(n < sizeof(pattern), "pattern overflow");
    TEST_ASSERT_FALSE_MESSAGE(strstr(json, pattern) != NULL, pattern);
}

TableDA* tableDA;
char* input;
char* response;

void setUp(void) {
    
}

void tearDown(void) {
    free(input);
    free(response);
    free(tableDA);
}

void test_clean_slate(void) {
    remove("data/ctrlTable/ctrlTable.db");
    remove("data/ctrlTable/ctrlTable.meta");
    remove("data/joinTable/joinTable.db");
    remove("data/joinTable/joinTable.meta");
    remove("data/ctrlTest/ctrlTest.db");
}

void test_create_table(void) {
    tableDA = loadDatabase(DB_NAME);

    char createSQL[] = "CREATE TABLE ctrlTable ( id INT AUTO_INCREMENT, username VARCHAR(64), isAdmin BOOL );";
    input = strdup(createSQL);

    response = run(tableDA, input, DB_NAME);

    Table* table = findTable(tableDA, "ctrlTable");

    TEST_ASSERT_EQUAL_INT(0, table->rowCount);
    TEST_ASSERT_EQUAL_INT(3, table->schema.colDA->count);

    assert_json(response, "message", "\"Table creation successful");
}

void test_insert_table(void) {
    tableDA = loadDatabase(DB_NAME);

    char insertSQL[] = "INSERT INTO ctrlTable ( username, isAdmin ) VALUES ( 'Peanut', true ), ( 'Bunny', false );";
    input = strdup(insertSQL);

    response = run(tableDA, input, DB_NAME);

    Table* table = findTable(tableDA, "ctrlTable");

    TEST_ASSERT_EQUAL_INT(2, table->rowCount);

    assert_json(response, "message", "\"Record insertion successful");
}

void test_select_table(void) {
    tableDA = loadDatabase(DB_NAME);

    char insertSQL[] = "SELECT * FROM ctrlTable;";
    input = strdup(insertSQL);

    response = run(tableDA, input, DB_NAME);

    assert_json(response, "message", "\"Data retrieved successfully");
    assert_json(response, "id", "0");
    assert_json(response, "username", "\"Peanut\"");
    assert_json(response, "isAdmin", "1");
}

void test_create_second_table(void) {
    tableDA = loadDatabase(DB_NAME);

    char createSQL[] = "CREATE TABLE joinTable ( id INT AUTO_INCREMENT, firstname VARCHAR(64), surname VARCHAR(64) );";
    input = strdup(createSQL);

    response = run(tableDA, input, DB_NAME);

    Table* table = findTable(tableDA, "joinTable");

    TEST_ASSERT_EQUAL_INT(0, table->rowCount);
    TEST_ASSERT_EQUAL_INT(3, table->schema.colDA->count);

    assert_json(response, "message", "\"Table creation successful");

}

void test_insert_second_table(void) {
    tableDA = loadDatabase(DB_NAME);

    char insertSQL[] = "INSERT INTO joinTable ( firstname, surname ) VALUES ( 'Chris', 'Opie' ), ( 'Leah', 'Chen' );";
    input = strdup(insertSQL);

    response = run(tableDA, input, DB_NAME);

    Table* table = findTable(tableDA, "joinTable");

    TEST_ASSERT_EQUAL_INT(2, table->rowCount);

    assert_json(response, "message", "\"Record insertion successful");
}

void test_select_join_tables(void) {
    tableDA = loadDatabase(DB_NAME);

    char insertSQL[] = "SELECT * FROM ctrlTable JOIN joinTable ON ctrlTable.id = joinTable.id;";
    input = strdup(insertSQL);

    response = run(tableDA, input, DB_NAME);

    assert_json(response, "message", "\"Data retrieved successfully");
    assert_json(response, "id", "0");
    assert_json(response, "username", "\"Peanut\"");
    assert_json(response, "isAdmin", "1");
    assert_json(response, "firstname", "\"Chris\"");
    assert_json(response, "surname", "\"Opie\"");
}

void test_select_join_where_tables(void) {
    tableDA = loadDatabase(DB_NAME);

    char insertSQL[] = "SELECT * FROM ctrlTable JOIN joinTable ON ctrlTable.id = joinTable.id WHERE ctrlTable.id = 1;";
    input = strdup(insertSQL);

    response = run(tableDA, input, DB_NAME);

    assert_json(response, "message", "\"Data retrieved successfully");
    assert_false_json(response, "id", "0");
    assert_json(response, "id", "1");

    assert_false_json(response, "username", "\"Peanut\"");
    assert_json(response, "username", "\"Bunny\"");
}

void test_select_join_where_cols_tables(void) {
    tableDA = loadDatabase(DB_NAME);

    char insertSQL[] = "SELECT joinTable.firstname, ctrlTable.isAdmin FROM ctrlTable JOIN joinTable ON ctrlTable.id = joinTable.id WHERE ctrlTable.id = 1;";
    input = strdup(insertSQL);

    response = run(tableDA, input, DB_NAME);

    assert_json(response, "message", "\"Data retrieved successfully");

    assert_false_json(response, "username", "\"Bunny\"");
    assert_json(response, "firstname", "\"Leah\"");
}

void test_drop_table(void) {
    tableDA = loadDatabase(DB_NAME);

    char insertSQL[] = "DROP TABLE ctrlTable;";
    input = strdup(insertSQL);

    response = run(tableDA, input, DB_NAME);

    Table* table = findTable(tableDA, "ctrlTable");

    TEST_ASSERT_NULL_MESSAGE(table, "attempt find table");

    FILE* fpMeta = fopen("data/ctrlTable/ctrlTable.meta", "r");
    TEST_ASSERT_NULL_MESSAGE(fpMeta, "attempt load table metadata");
    
    FILE* fpData = fopen("data/ctrlTable/ctrlTable.db", "r");
    TEST_ASSERT_NULL_MESSAGE(fpData, "attempt load table data");

    assert_json(response, "message", "\"Table deleted successfully");
}


int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_clean_slate);
    RUN_TEST(test_create_table);
    RUN_TEST(test_insert_table);
    RUN_TEST(test_select_table);
    
    // test JOIN
    RUN_TEST(test_create_second_table);
    RUN_TEST(test_insert_second_table);
    RUN_TEST(test_select_join_tables);
    RUN_TEST(test_select_join_where_tables);
    RUN_TEST(test_select_join_where_cols_tables);
    
    RUN_TEST(test_drop_table);
}
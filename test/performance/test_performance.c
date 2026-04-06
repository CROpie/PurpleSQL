#include "./unity/src/unity.h"

#include <string.h>
#include <stdlib.h>

#include "controller.h"

#define DB_NAME "perfTest"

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
    free(tableDA);
}

void test_perf_clean_slate(void) {
    remove("data/perfOne/perfOne.db");
    remove("data/perfOne/perfOne.meta");
    remove("data/perfTest/perfTest.db");
}

void test_perf_create_table(void) {
    tableDA = loadDatabase(DB_NAME);

    char createSQL[] = "CREATE TABLE perfOne ( id INT AUTO_INCREMENT, username VARCHAR(32), isAdmin BOOL );";
    input = strdup(createSQL);

    response = run(tableDA, input, DB_NAME);

    Table* table = findTable(tableDA, "perfOne");

    TEST_ASSERT_NOT_NULL(table);
    TEST_ASSERT_EQUAL_INT(0, table->rowCount);
    TEST_ASSERT_EQUAL_INT(3, table->schema.colDA->count);

    assert_json(response, "message", "\"Table creation successful");
}

void test_perf_insert_1000000_rows(void) {
    tableDA = loadDatabase(DB_NAME);

    int N = 1000000;
    char insertSQL[256];

    double start = now_s();

    for (int i = 0; i < N; i++) {
        snprintf(insertSQL, sizeof(insertSQL), "INSERT INTO perfOne (username, isAdmin) VALUES ('username%d', true);", i);
        run(tableDA, insertSQL, DB_NAME);
    }

    double elapsed = now_s() - start;

    printf("elapsed time: %.4f s\n", elapsed);

    Table* table = findTable(tableDA, "perfOne");

    TEST_ASSERT_NOT_NULL(table);
    TEST_ASSERT_EQUAL_INT(N, table->rowCount);

    // just to see how many pages are created: 9524 in 12.9 seconds
    // TEST_ASSERT_EQUAL_INT(1, table->pageDA->count);
}

void test_perf_drop_million_table(void) {
    tableDA = loadDatabase(DB_NAME);

    char insertSQL[] = "DROP TABLE perfOne;";
    input = strdup(insertSQL);

    response = run(tableDA, input, DB_NAME);

    Table* table = findTable(tableDA, "perfOne");

    TEST_ASSERT_NULL(table);
    assert_json(response, "message", "\"Table deleted successfully");
}

void test_perf_create_100000_table(void) {
    tableDA = loadDatabase(DB_NAME);

    char createSQL[] = "CREATE TABLE perfTwo ( id INT AUTO_INCREMENT, username VARCHAR(32), isAdmin BOOL );";
    input = strdup(createSQL);

    response = run(tableDA, input, DB_NAME);

    Table* table = findTable(tableDA, "perfTwo");

    TEST_ASSERT_NOT_NULL(table);
    TEST_ASSERT_EQUAL_INT(0, table->rowCount);
    TEST_ASSERT_EQUAL_INT(3, table->schema.colDA->count);

    assert_json(response, "message", "\"Table creation successful");
}

void test_perf_insert_100000_rows(void) {
    tableDA = loadDatabase(DB_NAME);

    int N = 100000;
    char insertSQL[256];

    double start = now_s();

    for (int i = 0; i < N; i++) {
        snprintf(insertSQL, sizeof(insertSQL), "INSERT INTO perfTwo (username, isAdmin) VALUES ('username%d', true);", i);
        run(tableDA, insertSQL, DB_NAME);
    }

    double elapsed = now_s() - start;

    printf("elapsed time: %.4f s\n", elapsed);

    Table* table = findTable(tableDA, "perfTwo");

    TEST_ASSERT_NOT_NULL(table);
    TEST_ASSERT_EQUAL_INT(N, table->rowCount);

    /*
        Works with 10 rows, but not with 100.
        Issue is occurring within json response generation
        Didn't seem to help raising the MAX_JSON_SIZE
        Maybe print the response to a file bit by bit? To see after how many characters the issue exists
    */

}

void test_perf_select_all(void) {
    tableDA = loadDatabase(DB_NAME);

    char createSQL[] = "SELECT * FROM perfTwo;";
    input = strdup(createSQL);

    double start = now_s();

    response = run(tableDA, input, DB_NAME);

    double elapsed = now_s() - start;

    printf("elapsed time: %.4f s\n", elapsed);

    Table* table = findTable(tableDA, "perfTwo");

    TEST_ASSERT_NOT_NULL(table);

    assert_json(response, "message", "\"Data retrieved successfully");
}

void test_perf_create_join_table_1(void) {
    tableDA = loadDatabase(DB_NAME);

    char createSQL[] = "CREATE TABLE joinOne ( id INT AUTO_INCREMENT, username VARCHAR(32), isAdmin BOOL );";
    input = strdup(createSQL);

    response = run(tableDA, input, DB_NAME);

    Table* table = findTable(tableDA, "joinOne");

    TEST_ASSERT_NOT_NULL(table);
    TEST_ASSERT_EQUAL_INT(0, table->rowCount);
    TEST_ASSERT_EQUAL_INT(3, table->schema.colDA->count);

    assert_json(response, "message", "\"Table creation successful");
}

void test_perf_insert_joinOne_10000_rows(void) {
    tableDA = loadDatabase(DB_NAME);

    int N = 10000;
    char insertSQL[256];

    double start = now_s();

    for (int i = 0; i < N; i++) {
        snprintf(insertSQL, sizeof(insertSQL), "INSERT INTO joinOne (username, isAdmin) VALUES ('username%d', true);", i);
        run(tableDA, insertSQL, DB_NAME);
    }

    double elapsed = now_s() - start;

    printf("elapsed time: %.4f s\n", elapsed);

    Table* table = findTable(tableDA, "joinOne");

    TEST_ASSERT_NOT_NULL(table);
    TEST_ASSERT_EQUAL_INT(N, table->rowCount);
}

void test_perf_create_join_table_2(void) {
    tableDA = loadDatabase(DB_NAME);

    char createSQL[] = "CREATE TABLE joinTwo ( id INT AUTO_INCREMENT, firstname VARCHAR(32), surname VARCHAR(32) );";
    input = strdup(createSQL);

    response = run(tableDA, input, DB_NAME);

    Table* table = findTable(tableDA, "joinTwo");

    TEST_ASSERT_NOT_NULL(table);
    TEST_ASSERT_EQUAL_INT(0, table->rowCount);
    TEST_ASSERT_EQUAL_INT(3, table->schema.colDA->count);

    assert_json(response, "message", "\"Table creation successful");
}

void test_perf_insert_joinTwo_10000_rows(void) {
    tableDA = loadDatabase(DB_NAME);

    int N = 10000;
    char insertSQL[256];

    double start = now_s();

    for (int i = 0; i < N; i++) {
        snprintf(insertSQL, sizeof(insertSQL), "INSERT INTO joinTwo (firstname, surname) VALUES ('firstname%d', 'surname%d');", i, i);
        run(tableDA, insertSQL, DB_NAME);
    }

    double elapsed = now_s() - start;

    printf("elapsed time: %.4f s\n", elapsed);

    Table* table = findTable(tableDA, "joinTwo");

    TEST_ASSERT_NOT_NULL(table);
    TEST_ASSERT_EQUAL_INT(N, table->rowCount);
}

void test_perf_join_select_all_10000_x_10000(void) {
    tableDA = loadDatabase(DB_NAME);

    char createSQL[] = "SELECT * FROM joinOne JOIN joinTwo ON joinOne.id = joinTwo.id;";
    input = strdup(createSQL);

    double start = now_s();

    response = run(tableDA, input, DB_NAME);

    double elapsed = now_s() - start;

    printf("elapsed time: %.4f s\n", elapsed);

    assert_json(response, "message", "\"Data retrieved successfully");
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_perf_clean_slate);
    // Perf Test for single table row insertion and selection
//     RUN_TEST(test_perf_create_100000_table);
//     RUN_TEST(test_perf_insert_100000_rows);
//     RUN_TEST(test_perf_select_all);

    // Perf Test for JOIN (100 rows)
    RUN_TEST(test_perf_create_join_table_1);
    RUN_TEST(test_perf_insert_joinOne_10000_rows);
    RUN_TEST(test_perf_create_join_table_2);
    RUN_TEST(test_perf_insert_joinTwo_10000_rows);
    RUN_TEST(test_perf_join_select_all_10000_x_10000);
}


/*
    STATISTICS
    rows | insert (s) | select all (s) | table size (MB)
    10,000 | 0.1562 | 0.2397
    100,000 | 2.74 | 41.2 | 3.9MB

    JOIN
    10000 x 10000
    (both auto-increment)
    columnsA | columnsB | time (s)
    3 | 3 | 1.25
*/
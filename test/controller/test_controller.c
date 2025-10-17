#include "./unity/src/unity.h"

#include <string.h>
#include <stdlib.h>

#include "controller.h"

#define DB_NAME "ctrlTest"

TableDA* tableDA;

void setUp(void) {
    
}

void tearDown(void) {}

void test_clean_slate(void) {
    remove("data/ctrlTable/ctrlTable.db");
    remove("data/ctrlTable/ctrlTable.meta");
    remove("data/joinTable/joinTable.db");
    remove("data/joinTable/joinTable.meta");
    remove("data/ctrlTest/ctrlTest.db");
}

void test_create_table(void) {
    TableDA* tableDA = tableDA = loadDatabase(DB_NAME);

    char createSQL[] = "CREATE TABLE ctrlTable ( id INT AUTO_INCREMENT, username VARCHAR(64), isAdmin BOOL );";
    char* input = strdup(createSQL);

    char* response = run(tableDA, input, DB_NAME);

    printf("response: %s\n", response);

    Table* table = findTable(tableDA, "ctrlTable");

    TEST_ASSERT_EQUAL_INT(0, table->rowCount);
    TEST_ASSERT_EQUAL_INT(3, table->schema.colDA->count);

    free(input);
    free(response);
    free(tableDA);
}

void test_insert_table(void) {
    TableDA* tableDA = tableDA = loadDatabase(DB_NAME);

    char insertSQL[] = "INSERT INTO ctrlTable ( username, isAdmin ) VALUES ( 'Peanut', true ), ( 'Bunny', false );";
    char* input = strdup(insertSQL);

    char* response = run(tableDA, input, DB_NAME);

    printf("response: %s\n", response);

    Table* table = findTable(tableDA, "ctrlTable");

    TEST_ASSERT_EQUAL_INT(2, table->rowCount);

    free(input);
    free(response);
    free(tableDA);
}

void test_select_table(void) {
    TableDA* tableDA = loadDatabase(DB_NAME);

    char insertSQL[] = "SELECT * FROM ctrlTable;";
    char* input = strdup(insertSQL);

    char* response = run(tableDA, input, DB_NAME);

    printf("response: %s\n", response);

    free(input);
    free(response);
    free(tableDA);
}

void test_create_second_table(void) {
    TableDA* tableDA = tableDA = loadDatabase(DB_NAME);

    char createSQL[] = "CREATE TABLE joinTable ( id INT AUTO_INCREMENT, firstname VARCHAR(64), surname VARCHAR(64) );";
    char* input = strdup(createSQL);

    char* response = run(tableDA, input, DB_NAME);

    printf("response: %s\n", response);

    Table* table = findTable(tableDA, "joinTable");

    TEST_ASSERT_EQUAL_INT(0, table->rowCount);
    TEST_ASSERT_EQUAL_INT(3, table->schema.colDA->count);

    free(input);
    free(response);
    free(tableDA);
}

void test_insert_second_table(void) {
    TableDA* tableDA = tableDA = loadDatabase(DB_NAME);

    char insertSQL[] = "INSERT INTO joinTable ( firstname, surname ) VALUES ( 'Chris', 'Opie' ), ( 'Leah', 'Chen' );";
    char* input = strdup(insertSQL);

    char* response = run(tableDA, input, DB_NAME);

    printf("response: %s\n", response);

    Table* table = findTable(tableDA, "joinTable");

    TEST_ASSERT_EQUAL_INT(2, table->rowCount);

    free(input);
    free(response);
    free(tableDA);
}

void test_select_join_tables(void) {
    TableDA* tableDA = loadDatabase(DB_NAME);

    char insertSQL[] = "SELECT * FROM ctrlTable JOIN joinTable ON ctrlTable.id = joinTable.id;";
    char* input = strdup(insertSQL);

    char* response = run(tableDA, input, DB_NAME);

    printf("response: %s\n", response);

    free(input);
    free(response);
    free(tableDA);
}

void test_select_join_where_tables(void) {
    TableDA* tableDA = loadDatabase(DB_NAME);

    char insertSQL[] = "SELECT * FROM ctrlTable JOIN joinTable ON ctrlTable.id = joinTable.id WHERE ctrlTable.id = 1;";
    char* input = strdup(insertSQL);

    char* response = run(tableDA, input, DB_NAME);

    printf("response: %s\n", response);

    free(input);
    free(response);
    free(tableDA);
}

void test_select_join_where_cols_tables(void) {
    TableDA* tableDA = loadDatabase(DB_NAME);

    char insertSQL[] = "SELECT joinTable.firstname, ctrlTable.isAdmin FROM ctrlTable JOIN joinTable ON ctrlTable.id = joinTable.id WHERE ctrlTable.id = 1;";
    char* input = strdup(insertSQL);

    char* response = run(tableDA, input, DB_NAME);

    printf("response: %s\n", response);

    free(input);
    free(response);
    free(tableDA);
}

void test_drop_table(void) {
    TableDA* tableDA = loadDatabase(DB_NAME);

    char insertSQL[] = "DROP TABLE ctrlTable;";
    char* input = strdup(insertSQL);

    char* response = run(tableDA, input, DB_NAME);

    Table* table = findTable(tableDA, "ctrlTable");

    TEST_ASSERT_NULL_MESSAGE(table, "attempt find table");

    FILE* fpMeta = fopen("data/ctrlTable/ctrlTable.meta", "r");
    TEST_ASSERT_NULL_MESSAGE(fpMeta, "attempt load table metadata");
    
    FILE* fpData = fopen("data/ctrlTable/ctrlTable.db", "r");
    TEST_ASSERT_NULL_MESSAGE(fpData, "attempt load table data");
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
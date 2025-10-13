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

    char insertSQL[] = "INSERT INTO ctrlTable ( username, isAdmin ) VALUES ( 'Chris', true ), ( 'Leah', false );";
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
    RUN_TEST(test_drop_table);
}
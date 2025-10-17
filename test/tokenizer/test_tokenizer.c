#include "./unity/src/unity.h"
#include "tokenizer.h"
#include "string.h"
#include "stdlib.h"

void setUp(void) {}

void tearDown(void) {}

/* trimWhitespace */
// CANNOT pass sql as char* because char* is read-only memory, and trimWhitespace mutates it
void test_trimWhitespace_spaces(void) {
    char sql[] = "   CREATE TABLE    myTable   (   id    INT   ,   isDeleted    BOOL   ,   message    VARCHAR(255)   )   ;   ";
    char expected[] = "CREATE TABLE    myTable   (   id    INT   ,   isDeleted    BOOL   ,   message    VARCHAR(255)   )   ;";
    char* input = strdup(sql);
    char* trimmed = trimWhitespace(input);

    TEST_ASSERT_EQUAL_STRING(expected, trimmed);

    free(input);
}

void test_trimWhitespace_variety(void) {
    char sql[] = "   \n \t CREATE TABLE    myTable   (   id    INT   ,   isDeleted    BOOL   ,   message    VARCHAR(255)   )   ;\n \t   ";
    char expected[] = "CREATE TABLE    myTable   (   id    INT   ,   isDeleted    BOOL   ,   message    VARCHAR(255)   )   ;";
    char* input = strdup(sql);
    char* trimmed = trimWhitespace(input);

    TEST_ASSERT_EQUAL_STRING(expected, trimmed);

    free(input);
}

/* extractWord */
void test_extractWord_create(void) {
    char* sql = "CREATE TABLE    myTable";
    char* expected = "CREATE";

    char* extracted = extractWord(&sql);

    TEST_ASSERT_EQUAL_STRING(expected, extracted);

    free(extracted);
}

void test_extractWord_tableName_space(void) {
    char* sql = "myTable (id INT AUTO);";
    char* expected = "myTable";

    char* extracted = extractWord(&sql);

    TEST_ASSERT_EQUAL_STRING(expected, extracted);

    free(extracted);
}

void test_extractWord_tableName_semicolon(void) {
    char* sql = "myTable;";
    char* expected = "myTable";

    char* extracted = extractWord(&sql);

    TEST_ASSERT_EQUAL_STRING(expected, extracted);
    
    free(extracted);
}

void test_extractWord_tableName_nosemicolon(void) {
    char* sql = "myTable";
    char* expected = "myTable";

    char* extracted = extractWord(&sql);

    TEST_ASSERT_EQUAL_STRING(expected, extracted);
    
    free(extracted);
}

void test_extractWord_no_content(void) {
    char* sql = "";

    char* extracted = extractWord(&sql);

    TEST_ASSERT_NULL(extracted);
    
    free(extracted);
}

void test_extractWord_select_colName_space(void) {
    char* sql = "id , message FROM myTable;";
    char* expected = "id";

    char* extracted = extractWord(&sql);

    TEST_ASSERT_EQUAL_STRING(expected, extracted);
    
    free(extracted);
}

void test_extractWord_select_colName_nospace(void) {
    char* sql = "id,message FROM myTable;";
    char* expected = "id";

    char* extracted = extractWord(&sql);

    TEST_ASSERT_EQUAL_STRING(expected, extracted);

    free(extracted);
}

void test_extractWord_where_colName_space(void) {
    char* sql = "id = 1;";
    char* expected = "id";

    char* extracted = extractWord(&sql);

    TEST_ASSERT_EQUAL_STRING(expected, extracted);
    
    free(extracted);
}


void test_extractWord_where_colName_nospace(void) {
    char* sql = "id=1;";
    char* expected = "id";

    char* extracted = extractWord(&sql);

    TEST_ASSERT_EQUAL_STRING(expected, extracted);
    
    free(extracted);
}

/* extractParens */
void test_extractParens_no_inner_parens(void) {
    char* sql = "(id INT AUTO, message text) VALUES ( ... );";
    char* expected = "id INT AUTO, message text";

    char* extracted = extractParensExclusive(&sql);

    TEST_ASSERT_EQUAL_STRING(expected, extracted);
    
    free(extracted);
}

void test_extractParens_inner_parens(void) {
    char* sql = "(id INT AUTO, message VARCHAR(255)) VALUES ( ... );";
    char* expected = "id INT AUTO, message VARCHAR(255)";

    char* extracted = extractParensExclusive(&sql);

    TEST_ASSERT_EQUAL_STRING(expected, extracted);
    
    free(extracted);
}

void test_extractParens_mismatch(void) {
    char* sql = "(id INT AUTO, message VARCHAR(255) VALUES ( ... );";

    char* extracted = extractParensExclusive(&sql);

    TEST_ASSERT_NULL(extracted);
}

void test_extractParens_no_opening_paren(void) {
    char* sql = "id INT AUTO, message VARCHAR(255) VALUES ( ... );";

    char* extracted = extractParensExclusive(&sql);

    TEST_ASSERT_NULL(extracted);
}

/* extractOperand */

void test_extractOperand_space(void) {
    char* sql = "= 1;";
    char* expected = "=";

    char* extracted = extractOperand(&sql);

    TEST_ASSERT_EQUAL_STRING(expected, extracted);
    
    free(extracted);
}

void test_extractOperand_nospace(void) {
    char* sql = "=1;";
    char* expected = "=";

    char* extracted = extractOperand(&sql);

    TEST_ASSERT_EQUAL_STRING(expected, extracted);
    
    free(extracted);
}

/* extractParensString */
void test_extractParensString_comma(void) {
    char str[] = "'hello, my name is chris'";
    char* input = strdup(str);

    char* expected = "hello, my name is chris";

    char* extracted = extractParensString(&input);

    TEST_ASSERT_EQUAL_STRING(expected, extracted);
    
    free(extracted);
}

void test_extractParensString_escaped_quote(void) {
    char str[] = "'hi chris, I''m leah'";
    char* input = strdup(str);

    char* expected = "hi chris, I'm leah";

    char* extracted = extractParensString(&input);

    TEST_ASSERT_EQUAL_STRING(expected, extracted);
    
    free(extracted);
}

/* Component Test: tokenize */
// CANNOT pass sql as char* because char* is read-only memory, and trimWhitespace mutates it
void test_tokenize_create_whitespace(void) {
    char sql[] = "   CREATE TABLE    myTable   (   id    INT   ,   isDeleted    BOOL   ,   message    VARCHAR(255)   )   ;   ";

    char* input = strdup(sql);

    TokenArray* arr = tokenize(sql);

    TEST_ASSERT_EQUAL_STRING("CREATE", arr->tokens[0]);
    TEST_ASSERT_EQUAL_STRING("TABLE", arr->tokens[1]);
    TEST_ASSERT_EQUAL_STRING("myTable", arr->tokens[2]);
    TEST_ASSERT_EQUAL_STRING("   id    INT   ,   isDeleted    BOOL   ,   message    VARCHAR(255)   ", arr->tokens[3]);
    TEST_ASSERT_EQUAL_INT(4, arr->tokenCount);

    free(input);
    freeTokenArray(arr);
}

void test_tokenize_create_nowhitespace(void) {
    char sql[] = "CREATE TABLE myTable(id INT,isDeleted BOOL,message VARCHAR(255));";

    char* input = strdup(sql);

    TokenArray* arr = tokenize(sql);

    TEST_ASSERT_EQUAL_STRING("CREATE", arr->tokens[0]);
    TEST_ASSERT_EQUAL_STRING("TABLE", arr->tokens[1]);
    TEST_ASSERT_EQUAL_STRING("myTable", arr->tokens[2]);
    TEST_ASSERT_EQUAL_STRING("id INT,isDeleted BOOL,message VARCHAR(255)", arr->tokens[3]);
    TEST_ASSERT_EQUAL_INT(4, arr->tokenCount);

    free(input);
    freeTokenArray(arr);
}

void test_tokenize_insert_whitespace(void) {
    char sql[] = 
    "   INSERT INTO  myTable (   id   ,   message   ) "
    "   VALUES   (   1   ,   'hi'   )   ,   (   2   ,   'hello'   )   ;   ";

    char* input = strdup(sql);

    TokenArray* arr = tokenize(sql);

    TEST_ASSERT_EQUAL_STRING("INSERT", arr->tokens[0]);
    TEST_ASSERT_EQUAL_STRING("INTO", arr->tokens[1]);
    TEST_ASSERT_EQUAL_STRING("myTable", arr->tokens[2]);
    TEST_ASSERT_EQUAL_STRING("   id   ,   message   ", arr->tokens[3]);
    TEST_ASSERT_EQUAL_STRING("VALUES", arr->tokens[4]);
    TEST_ASSERT_EQUAL_STRING("   1   ,   'hi'   ", arr->tokens[5]);
    TEST_ASSERT_EQUAL_STRING("   2   ,   'hello'   ", arr->tokens[6]);
    TEST_ASSERT_EQUAL_INT(7, arr->tokenCount);

    free(input);
    freeTokenArray(arr);
}

void test_tokenize_insert_nowhitespace(void) {
    char sql[] = 
    "INSERT INTO myTable(id,message)VALUES(1,'hi'),(2,'hello');";

    char* input = strdup(sql);

    TokenArray* arr = tokenize(sql);

    TEST_ASSERT_EQUAL_STRING("INSERT", arr->tokens[0]);
    TEST_ASSERT_EQUAL_STRING("INTO", arr->tokens[1]);
    TEST_ASSERT_EQUAL_STRING("myTable", arr->tokens[2]);
    TEST_ASSERT_EQUAL_STRING("id,message", arr->tokens[3]);
    TEST_ASSERT_EQUAL_STRING("VALUES", arr->tokens[4]);
    TEST_ASSERT_EQUAL_STRING("1,'hi'", arr->tokens[5]);
    TEST_ASSERT_EQUAL_STRING("2,'hello'", arr->tokens[6]);
    TEST_ASSERT_EQUAL_INT(7, arr->tokenCount);

    free(input);
    freeTokenArray(arr);
}

void test_tokenize_select_star_whitespace(void) {
    char sql[] = "   SELECT   *   FROM   myTable   ;   ";

    char* input = strdup(sql);

    TokenArray* arr = tokenize(sql);

    TEST_ASSERT_EQUAL_STRING("SELECT", arr->tokens[0]);
    TEST_ASSERT_EQUAL_STRING("*", arr->tokens[1]);
    TEST_ASSERT_EQUAL_STRING("FROM", arr->tokens[2]);
    TEST_ASSERT_EQUAL_STRING("myTable", arr->tokens[3]);
    TEST_ASSERT_EQUAL_INT(4, arr->tokenCount);

    free(input);
    freeTokenArray(arr);
}

void test_tokenize_select_star_nowhitespace(void) {
    char sql[] = "SELECT * FROM myTable;";

    char* input = strdup(sql);

    TokenArray* arr = tokenize(sql);

    TEST_ASSERT_EQUAL_STRING("SELECT", arr->tokens[0]);
    TEST_ASSERT_EQUAL_STRING("*", arr->tokens[1]);
    TEST_ASSERT_EQUAL_STRING("FROM", arr->tokens[2]);
    TEST_ASSERT_EQUAL_STRING("myTable", arr->tokens[3]);
    TEST_ASSERT_EQUAL_INT(4, arr->tokenCount);

    free(input);
    freeTokenArray(arr);
}

void test_tokenize_select_cols_whitespace(void) {
    char sql[] = "   SELECT   id   ,  message   FROM   myTable   ;   ";

    char* input = strdup(sql);

    TokenArray* arr = tokenize(sql);

    TEST_ASSERT_EQUAL_STRING("SELECT", arr->tokens[0]);
    TEST_ASSERT_EQUAL_STRING("id", arr->tokens[1]);
    TEST_ASSERT_EQUAL_STRING("message", arr->tokens[2]);
    TEST_ASSERT_EQUAL_STRING("FROM", arr->tokens[3]);
    TEST_ASSERT_EQUAL_STRING("myTable", arr->tokens[4]);
    TEST_ASSERT_EQUAL_INT(5, arr->tokenCount);

    free(input);
    freeTokenArray(arr);
}

void test_tokenize_select_cols_nowhitespace(void) {
    char sql[] = "SELECT id,message FROM myTable;";

    char* input = strdup(sql);

    TokenArray* arr = tokenize(sql);

    TEST_ASSERT_EQUAL_STRING("SELECT", arr->tokens[0]);
    TEST_ASSERT_EQUAL_STRING("id", arr->tokens[1]);
    TEST_ASSERT_EQUAL_STRING("message", arr->tokens[2]);
    TEST_ASSERT_EQUAL_STRING("FROM", arr->tokens[3]);
    TEST_ASSERT_EQUAL_STRING("myTable", arr->tokens[4]);
    TEST_ASSERT_EQUAL_INT(5, arr->tokenCount);

    free(input);
    freeTokenArray(arr);
}

void test_tokenize_where_whitespace(void) {
    char sql[] = "   SELECT    *    FROM    myTable    WHERE    id   =   1   ;   ";

    char* input = strdup(sql);

    TokenArray* arr = tokenize(sql);

    TEST_ASSERT_EQUAL_STRING("SELECT", arr->tokens[0]);
    TEST_ASSERT_EQUAL_STRING("*", arr->tokens[1]);
    TEST_ASSERT_EQUAL_STRING("FROM", arr->tokens[2]);
    TEST_ASSERT_EQUAL_STRING("myTable", arr->tokens[3]);
    TEST_ASSERT_EQUAL_STRING("WHERE", arr->tokens[4]);
    TEST_ASSERT_EQUAL_STRING("id", arr->tokens[5]);
    TEST_ASSERT_EQUAL_STRING("=", arr->tokens[6]);
    TEST_ASSERT_EQUAL_STRING("1", arr->tokens[7]);
    TEST_ASSERT_EQUAL_INT(8, arr->tokenCount);

    free(input);
    freeTokenArray(arr);
}

void test_tokenize_where_nowhitespace(void) {
    char sql[] = "SELECT * FROM myTable WHERE id=1;";

    char* input = strdup(sql);

    TokenArray* arr = tokenize(sql);

    TEST_ASSERT_EQUAL_STRING("SELECT", arr->tokens[0]);
    TEST_ASSERT_EQUAL_STRING("*", arr->tokens[1]);
    TEST_ASSERT_EQUAL_STRING("FROM", arr->tokens[2]);
    TEST_ASSERT_EQUAL_STRING("myTable", arr->tokens[3]);
    TEST_ASSERT_EQUAL_STRING("WHERE", arr->tokens[4]);
    TEST_ASSERT_EQUAL_STRING("id", arr->tokens[5]);
    TEST_ASSERT_EQUAL_STRING("=", arr->tokens[6]);
    TEST_ASSERT_EQUAL_STRING("1", arr->tokens[7]);
    TEST_ASSERT_EQUAL_INT(8, arr->tokenCount);

    free(input);
    freeTokenArray(arr);
}

void test_tokenize_join_nowhitespace(void) {
    char sql[] = "SELECT * FROM tableOne JOIN tableTwo ON tableOne.id=tableTwo.id;";

    char* input = strdup(sql);

    TokenArray* arr = tokenize(sql);

    TEST_ASSERT_EQUAL_STRING("SELECT", arr->tokens[0]);
    TEST_ASSERT_EQUAL_STRING("*", arr->tokens[1]);
    TEST_ASSERT_EQUAL_STRING("FROM", arr->tokens[2]);
    TEST_ASSERT_EQUAL_STRING("tableOne", arr->tokens[3]);
    TEST_ASSERT_EQUAL_STRING("JOIN", arr->tokens[4]);
    TEST_ASSERT_EQUAL_STRING("tableTwo", arr->tokens[5]);
    TEST_ASSERT_EQUAL_STRING("ON", arr->tokens[6]);
    TEST_ASSERT_EQUAL_STRING("tableOne.id", arr->tokens[7]);
    TEST_ASSERT_EQUAL_STRING("=", arr->tokens[8]);
    TEST_ASSERT_EQUAL_STRING("tableTwo.id", arr->tokens[9]);
    TEST_ASSERT_EQUAL_INT(10, arr->tokenCount);

    free(input);
    freeTokenArray(arr);
}

void test_tokenize_parens_createcols(void) {
    char sql[] = "id INT AUTO, message VARCHAR(255), isDeleted BOOL";

    char* input = strdup(sql);

    TokenArray* arr = tokenizeInnerParens(sql);

    TEST_ASSERT_EQUAL_STRING("id", arr->tokens[0]);
    TEST_ASSERT_EQUAL_STRING("INT", arr->tokens[1]);
    TEST_ASSERT_EQUAL_STRING("AUTO", arr->tokens[2]);
    TEST_ASSERT_EQUAL_STRING(",", arr->tokens[3]);
    TEST_ASSERT_EQUAL_STRING("message", arr->tokens[4]);
    TEST_ASSERT_EQUAL_STRING("VARCHAR(255)", arr->tokens[5]);
    TEST_ASSERT_EQUAL_STRING(",", arr->tokens[6]);
    TEST_ASSERT_EQUAL_STRING("isDeleted", arr->tokens[7]);
    TEST_ASSERT_EQUAL_STRING("BOOL", arr->tokens[8]);
    TEST_ASSERT_EQUAL_INT(9, arr->tokenCount);

    free(input);
    freeTokenArray(arr);
}

void test_tokenize_parens_insertcols(void) {
    char sql[] = "id, message, isDeleted";

    char* input = strdup(sql);

    TokenArray* arr = tokenizeInnerParens(sql);

    TEST_ASSERT_EQUAL_STRING("id", arr->tokens[0]);
    TEST_ASSERT_EQUAL_STRING(",", arr->tokens[1]);
    TEST_ASSERT_EQUAL_STRING("message", arr->tokens[2]);
    TEST_ASSERT_EQUAL_STRING(",", arr->tokens[3]);
    TEST_ASSERT_EQUAL_STRING("isDeleted", arr->tokens[4]);
    TEST_ASSERT_EQUAL_INT(5, arr->tokenCount);

    free(input);
    freeTokenArray(arr);
}

void test_tokenize_parens_insertrows(void) {
    char sql[] = "1, 'this isn''t my string'";

    char* input = strdup(sql);

    TokenArray* arr = tokenizeInnerParens(sql);

    TEST_ASSERT_EQUAL_STRING("1", arr->tokens[0]);
    TEST_ASSERT_EQUAL_STRING(",", arr->tokens[1]);
    TEST_ASSERT_EQUAL_STRING("this isn't my string", arr->tokens[2]);
    TEST_ASSERT_EQUAL_INT(3, arr->tokenCount);

    free(input);
    freeTokenArray(arr);
}



int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_trimWhitespace_spaces);
    RUN_TEST(test_trimWhitespace_variety);

    RUN_TEST(test_extractWord_create);
    RUN_TEST(test_extractWord_tableName_space);
    RUN_TEST(test_extractWord_tableName_semicolon);
    RUN_TEST(test_extractWord_tableName_nosemicolon);
    RUN_TEST(test_extractWord_no_content);
    RUN_TEST(test_extractWord_select_colName_space);
    RUN_TEST(test_extractWord_select_colName_nospace);
    RUN_TEST(test_extractWord_where_colName_space);
    RUN_TEST(test_extractWord_where_colName_nospace);

    RUN_TEST(test_extractParens_no_inner_parens);
    RUN_TEST(test_extractParens_inner_parens);
    RUN_TEST(test_extractParens_mismatch);
    RUN_TEST(test_extractParens_no_opening_paren);

    RUN_TEST(test_extractOperand_space);
    RUN_TEST(test_extractOperand_nospace);

    RUN_TEST(test_extractParensString_comma);
    RUN_TEST(test_extractParensString_escaped_quote);

    RUN_TEST(test_tokenize_create_whitespace);
    RUN_TEST(test_tokenize_create_nowhitespace);

    RUN_TEST(test_tokenize_insert_whitespace);
    RUN_TEST(test_tokenize_insert_nowhitespace);

    RUN_TEST(test_tokenize_select_star_whitespace);
    RUN_TEST(test_tokenize_select_star_nowhitespace);
    RUN_TEST(test_tokenize_select_cols_whitespace);
    RUN_TEST(test_tokenize_select_cols_nowhitespace);

    RUN_TEST(test_tokenize_where_whitespace);
    RUN_TEST(test_tokenize_where_nowhitespace);

    RUN_TEST(test_tokenize_join_nowhitespace);

    RUN_TEST(test_tokenize_parens_createcols);
    RUN_TEST(test_tokenize_parens_insertcols);
    RUN_TEST(test_tokenize_parens_insertrows);
}
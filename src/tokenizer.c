#include "tokenizer.h"
/*
    TOKENIZER

    Take a SQL string and turn it into an array of strings
        Complete parentheses are taken as a single string
        Operands taken as separate strings
        Ignores commas
*/

/*
    char* strdup(const char* str1); [Dynamic Memory TR]
    returns a pointer to a null-terminated byte string, a duplicate of the string pointed to by str1
    function allocates dynamic memory (via malloc) (therefore need to free to avoid memory leak)
    is thread-safe
*/

/* 
    int isspace(int c);
    c must be: EOF (usually -1) or a value representable as unsigned char (between 0 and UCHAR_MAX)
    if pass a negative char (possible on platforms where char is signed and have chars outside ASCII) - undefined behaviour
    so safer version is:
         while (isspace(unsigned char)*str))
    Whitespace: ' ', '\f', '\n', '\r', '\t', '\v'
*/

/* 
    String Modification Tradeoff 
    1) return a pointer to the trimmed start:
        O cheap
        O no risk of buffer overflow
        X leading spaces are still in memory
        X must free the _original_ pointer, not the trimmed one
    2) mutate in place (shift contents left)
        O truly remove the spaces
        O no confusion about which pointer to free
        X more expensive (negligible for short strings)
        X permanently changing the caller's buffer
    3) make a new copy of the trimmed string while preserving the original
        X more things to malloc & free

    // This version uses 1)
*/

/*
    All equivalent:
    if (*str == 0)
    if (*str == '\0')
    if (!*str)
*/

/*
    void* memmove(void* dest, const void* src, size_t n);
    Copy n bytes from str to dest
    Handle overlapping memory safely (unlike memcpy)
*/

/*
    *(end + 1): dereference the pointer one step forward -> the next char in memory
    *end + 1: take value at end, add 1 -> arithmetic, not a memory location
*/

/*
    Take value out of VARCHAR parentheses
    Doesn't analyze the value, as long as it is INT it is ok
    Errors returned as -1
*/
int extractSizeAsInt(char* token) {
    if (strncmp(token, "VARCHAR", 7) != 0) return -1;

    char* ptr = token + 7;

    while (*ptr && *ptr != '(') ptr++;
    if (*ptr != '(') return -1;

    ptr++;

    char* start = ptr;

    while (*ptr && *ptr != ')') ptr++;
    if (!*ptr) return -1;

    size_t len = ptr - start;
    char num[16];
    memcpy(num, start, len);
    num[len] = '\0';

    char* endptr;
    int val = (int) strtol(num, &endptr, 10);
    if (*endptr != '\0' || val < 1) {
        val = -1;
    } else {
        // add extra space for null terminator
        val++;
    }

    return val;
}

/*
    Advance pointer to skip leading whitespace
    Trim trailing whitespace by setting a new null terminator
    Return new pointer to first non-whitespace character
    For all intents and purposes, the returned pointer behaves like any normal C string
    Only restriction: cannot call free(trimmed) - must call free from original pointer
*/
char* trimWhitespace(char* str) {
    char* end;

    while (isspace(*str)) str++;
    
    // string was all whitespace
    if (!*str) return str;

    // strlen(str): return length of string _excluding_ null terminator
    // set end to the character one before null terminator
    end = str + strlen(str) - 1;

    // move back until first non-whitespace char
    while (isspace(*end)) end--;

    // Write new null terminator
    *(end + 1) = '\0';

    return str;
}

/* For unit testing only */
void testPushToks(TokenArray* arr, const char* toks[], int count) {

    for (int i = 0; i < count; i++) {
        char* token = strdup(toks[i]);
        pushToken(arr, token);
    }
}

/* Extract Functions */
/*
   input: memory location of a string
   output: malloc'd tokenized string
   start char: any excluding ['(' ',' ';'] and operands
   terminating char (excluded): whitespace or one of [ '(' ';' '=' ',' ]
   side reaction: The caller’s pointer to the str updated to point to the position after the extracted word.
*/
char* extractWord(char** str) {

    char* ptr = *str;
    char* start = ptr;

    if (!*ptr) return NULL;

    // progress through string, stop on first whitespace or one of  [ '(' ';' '=' ',' ]
    while (!isspace(*ptr) && *ptr != '(' && *ptr != ';' && *ptr != '=' && *ptr != ',') ptr++;

    size_t len = ptr - start;

    char* word = malloc(len + 1);
    memcpy(word, start, len);
    word[len] = '\0';

    *str = ptr;

    return word;
}

char* extractParensWord(char** str) {

    char* ptr = *str;
    char* start = ptr;

    if (!*ptr) return NULL;

    // progress through string, stop on first whitespace or one of  [ ',' ]
    while (*ptr && !isspace(*ptr) && *ptr != ',') ptr++;

    size_t len = ptr - start;

    char* word = malloc(len + 1);
    memcpy(word, start, len);
    word[len] = '\0';

    *str = ptr;

    return word;
}

char* extractParensString(char** str) {

    char* ptr = *str;

    while (*ptr && isspace(*ptr)) ptr++;

    if (*ptr != '\'') return NULL;
    ptr++;

    size_t len = strlen(ptr) + 1;
    char* buffer = malloc(len);

    char* output = buffer;

    // progress through string, building up a replica string in the process
    // if 2 quotes are found in succession, only include a single one in the output
    // if only 1 quote, it is the end of the string
    while (*ptr) {

        if (*ptr == '\'') {
            if (*(ptr + 1) == '\'') {
                ptr++;
            } else {
                // skip closing quote
                ptr++;
                break;
            }
        }

        *output++ = *ptr++;
    }

    *output = '\0';
    *str = ptr;

    return buffer;
}

/*
    pass in address of pointer that points to a string that begins with '('
    read until all open parens have been closed
    point pointer to next position after ')'
    return "( ... )"
*/
char* extractParensInclusive(char** str) {

    char* ptr = *str;
    char* start = ptr;

    if (*ptr != '(') return NULL;

    int parensCount = 1;
    ptr++;

    // find end of parens
    while (*ptr && parensCount > 0) {

        if (*ptr == ')') parensCount--;
        else if (*ptr == '(') parensCount++;

        ptr++;
    }

    // unbalanced paren
    if (parensCount != 0) return NULL;

    // point end at closing paren
    char* end = ptr;

    // set length to start -> parens
    // replace closing parens with '\0'
    size_t len = end - start;
    char* parens = malloc(len + 1);
    memcpy(parens, start, len);
    parens[len] = '\0';

    // ptr++;

    // update caller pointer to first position after final ')'
    *str = ptr;

    return parens;
}

char* extractParensExclusive(char** str) {

    char* ptr = *str;

    if (*ptr != '(') return NULL;

    int parensCount = 1;
    ptr++;

    char* start = ptr;

    // progress through string, stop when parens are balanced (or end of string)
    // need to update for when parens is inside a quote (!)
    while (*ptr && parensCount > 0) {

        if (*ptr == ')') parensCount--;
        else if (*ptr == '(') parensCount++;

        ptr++;
    }

    // unbalanced paren
    if (parensCount != 0) return NULL;

    char* end = ptr - 1;

    // set length to start -> parens
    // replace closing parens with '\0'
    size_t len = end - start;
    char* parens = malloc(len + 1);
    memcpy(parens, start, len);
    parens[len] = '\0';

    // update caller pointer to first position after final ')'
    *str = ptr;

    return parens;
}

/*
    pass in address of pointer that points to a string that begins with an operand (eg '=')
    read until non-operand char
    point pointer to next position after operand
    return "="
*/
char* extractOperand(char** str) {

    char* ptr = *str;

    // handle operands
    // expand later to include other options
    if (*ptr == '=') {
        char* word = malloc(1 + 1);
        word[0] = *ptr;
        word[1] = '\0';
        ptr++;
        *str = ptr;
        return word;
    } else {
        return NULL;
    }
}

TokenArray* tokenizeParens(char* str) {

    char* ptr = str;

    TokenArray* arr = initTokenArray(4);

    while (*ptr) {

        // move to word or comma
        while (isspace(*ptr)) ptr++;

        // keep comma
        if (*ptr == ',')  {
            char* comma = malloc(1 + 1);
            comma[0] = *ptr;
            comma[1] = '\0';
            pushToken(arr, comma);
            ptr++;
            continue;
        }

        // extract word
        char* start = ptr;

        while (*ptr && !isspace(*ptr) && *ptr != ',') ptr++;

        size_t len = ptr - start;

        char* word = malloc(len + 1);
        memcpy(word, start, len);
        word[len] = '\0';

        pushToken(arr, word);
    }

    return arr;
}

/* TokenArray Functions */
TokenArray* initTokenArray(int capacity) {
    TokenArray* arr = calloc(sizeof(TokenArray), 1);
    arr->capacity = capacity;
    arr->tokenCount = 0;
    arr->tokens = calloc(arr->capacity * sizeof(char*), 1);
    return arr;
}

void pushToken(TokenArray* arr, char* token) {
    if (arr->tokenCount == arr->capacity) {
        int newCapacity = arr->capacity * 2;
        arr->tokens = realloc(arr->tokens, newCapacity * sizeof(char*));
        arr->capacity = newCapacity;
    }

    arr->tokens[arr->tokenCount++] = token;
}

void freeTokenArray(TokenArray* arr) {
    for (int i = 0; i < arr->tokenCount; i++) {
        free(arr->tokens[i]);
    }
    free(arr->tokens);
}

void printTokenArray(TokenArray* arr) {
    for (int i = 0; i < arr->tokenCount; i++) {
        printf("[[%d]: %s]\n", i, arr->tokens[i]);
    }
}

/* Orchestrator Function */
TokenArray* tokenize(char* str) {

    char* trimmed = trimWhitespace(str);

    TokenArray* arr = initTokenArray(4);

    // char* ptr = str;
    char* ptr = trimmed;

    while (*ptr) {

        // move to next word, skipping commas
        while (isspace(*ptr) || (*ptr == ',')) ptr++;

        char* token;

        if (*ptr == ';') break;

        if (*ptr == '(') {
            token = extractParensExclusive(&ptr);
        } else if (*ptr == '=') {
            token = extractOperand(&ptr);
        } else {
            token = extractWord(&ptr);
        }

        pushToken(arr, token);
    }

    return arr;
}

TokenArray* tokenizeInnerParens(char* str) {
    char* trimmed = trimWhitespace(str);

    TokenArray* arr = initTokenArray(4);

    // char* ptr = str;
    char* ptr = trimmed;

    while (*ptr) {

        // move to next word
        while (isspace(*ptr)) ptr++;

        if (!*ptr) break;

        char* token;

        if (*ptr == ',') {
            token = malloc(1 + 1);
            token[0] = *ptr;
            token[1] = '\0';
            ptr++;
        } else if (*ptr == '\'') {
            token = extractParensString(&ptr);
        } else {
            token = extractParensWord(&ptr);
        }

        if (!token) break;

        pushToken(arr, token);
    }

    return arr;
}
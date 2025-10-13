#ifndef TOKENIZER_H
#define TOKENIZER_H

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

typedef struct {
    char** tokens;
    int tokenCount;
    int capacity;
} TokenArray;

char* extractParensExclusive(char** str);

char* trimWhitespace(char* str);

void testPushToks(TokenArray* arr, const char* toks[], int count);

char* extractWord(char** str);
char* extractParensInclusive(char** str);
char* extractOperand(char** str);
char* extractParensString(char** str);
int extractSizeAsInt(char* token);

TokenArray* initTokenArray(int capacity);
void pushToken(TokenArray* arr, char* token);
void freeTokenArray(TokenArray* arr);
void printTokenArray(TokenArray* arr);

TokenArray* tokenize(char* str);
TokenArray* tokenizeInnerParens(char* str);

#endif
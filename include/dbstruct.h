#ifndef DBSTRUCT_H
#define DBSTRUCT_H

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#define PAGE_SIZE 4096
#define MAX_COL_NAME 31 // not including '\0'
#define MAX_TABLE_NAME 31 // not including '\0'
#define VARCHAR 128 // temporary value. includes '\0'

/* COMMON ENUMS */
typedef enum {
    OP_UNDEFINED,
    OP_EQ,
    OP_NEQ,
    OP_LT,
    OP_GT,
    OP_LTE,
    OP_GTE,
} Operator;

typedef enum {
    COL_UNDEFINED,
    COL_NONE,
    COL_AUTO_INCREMENT,
    COL_PRIMARY_KEY,
    COL_NOT_NULL,
    COL_UNIQUE
} ColAttr;

typedef enum {
    TYPE_UNDEFINED,
    TYPE_INT,
    TYPE_VARCHAR,
    TYPE_BOOL
} ColType;

/* PAGE STRUCT */

// unsigned 8-bit integer (== 1 byte)
typedef struct {
  uint8_t data[PAGE_SIZE];
} Page;

typedef struct {
    Page** pages;
    int count;
    int capacity;
} PageDA;

/* TABLE STRUCT */

typedef struct {
    char name[MAX_COL_NAME + 1];
    ColType type;
    bool attr[8];
} ColDef;

typedef struct {
    ColDef* colDefs;
    int colCount;
    size_t rowSize;
    int rowsPerPage;
} TableSchema;

typedef struct {
    char* name;
    PageDA* pageDA;
    int rowCount;
    TableSchema schema;
} Table;

typedef struct {
    Table** tables;
    int count;
    int capacity;
} TableDA;

typedef struct {
    char* name;
    TableDA* tableDA;
} Database;

/* ROW STRUCT */

typedef struct {
    union {
        bool boolV;
        int intV;
        char* strV;
    } as;
} Value;

// don't need valueCount - it is determined by the schema
typedef struct {
    bool isDeleted;
    Value* values;
} Row;

typedef struct {
    Row** rows;
    int count;
    int capacity;
} RowDA;

/* INSERT COMMAND */
typedef struct {
    char** values;
    int count;
    int capacity;
} I_Values_DA;

typedef struct {
    I_Values_DA* valuesDA;
} I_Row;

typedef struct {
    I_Row* rows;
    int count;
    int capacity;
} I_Rows_DA;

typedef struct {
    char** cols;
    int count;
    int capacity;
} I_Col_DA;

typedef struct {
    I_Col_DA* colDA;
    I_Rows_DA* rowsDA;
} I_Cmd;

/* CREATE COMMAND */
typedef struct {
    ColAttr* colAttrs;
    int count;
    int capacity;
} C_ColAttr_DA;

typedef struct {
    char* colName;
    ColType colType;
    C_ColAttr_DA* colAttrDA;
} C_Col;

typedef struct {
    C_Col* cols;
    int count;
    int capacity;
} C_Col_DA;

typedef struct {
    C_Col_DA* colDA;
} C_Cmd;

/* WHERE CLAUSE */
typedef struct {
    char* colName;
    Operator operator;
    char* value;
} W_Clause;

/* SELECT COMMAND */
typedef struct {
    char** cols;
    int count;
    int capacity;
} S_Col_DA;

typedef struct {
    bool isSelAll;
    S_Col_DA* colDA;
    W_Clause* w_clause;
} S_Cmd;

/* COMMAND */

typedef enum {
    CMD_UNDEFINED,
    CMD_ERROR,
    CMD_CREATE,
    CMD_INSERT,
    CMD_SELECT,
    CMD_DROP
} CmdType;

typedef struct {
    CmdType type;
    char* tableName;
    char* errMsg;

    union {
        C_Cmd* create;
        I_Cmd* insert;
        S_Cmd* select;
    } as;
} Command;

/* Helpers */

CmdType getCmdType(char* str);
ColType getColType(char* str);
ColAttr getColAttr(char* str);
Operator getOperator(char* str);

/* DATABASE ARRAY FUNCTIONS*/
/* Row */
RowDA* initRow_DA(int capacity);
void pushRow_DA(RowDA* da, Row* row);

/* Page */
PageDA* initPage_DA(int capacity);
void pushPage_DA(PageDA* da, Page* page);

/* Table */
TableDA* initTable_DA(int capacity);
void pushTable_DA(TableDA* da, Table* table);
Table* makeTable(char* tableName);
Table* findTable(TableDA* tableDA, char* tableName);

/* CREATE COMMAND ARRAY FUNCTIONS */
/* C_Col */
C_Col_DA* initC_Col_DA(int capacity);
void pushC_Col_DA(C_Col_DA* da, C_Col col);

/* C_ColAttr */
C_ColAttr_DA* initC_ColAttr_DA(int capacity);
void pushC_ColAttr_DA(C_ColAttr_DA* da, ColAttr colAttr);

/* INSERT COMMAND ARRAY FUNCTIONS */
/* I_Col */
I_Col_DA* initI_Col_DA(int capacity);
void pushI_Col_DA(I_Col_DA* da, char* col);

/* I_Rows */
I_Rows_DA* initI_Rows_DA(int capacity);
void pushI_Rows_DA(I_Rows_DA* da, I_Row row);

/* I_Values */
I_Values_DA* initI_Values_DA(int capacity);
void pushI_Values_DA(I_Values_DA* da, char* value);

/* SELECT COMMAND ARRAY FUNCTIONS */
/* S_Col */
S_Col_DA* initS_Col_DA(int capacity);
void pushS_Col_DA(S_Col_DA* da, char* col);

/* Freeing Chain */

void freeI_Values_DA(I_Values_DA* da);
void freeI_Row(I_Row* row);
void freeI_Rows_DA(I_Rows_DA* da);
void freeI_Col_DA(I_Col_DA* da);
void freeI_Cmd(I_Cmd* insert);

void freeC_ColAttr_DA(C_ColAttr_DA* da);
void freeC_Col(C_Col* col);
void freeC_Col_DA(C_Col_DA* da);
void freeC_Cmd(C_Cmd* create);

void freeCommand(Command* cmd);

#endif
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

// 0-7 will be used to index the array of bools which make up attr in Col struct
typedef enum {
    COL_NONE = 0,
    COL_AUTO_INCREMENT = 1,
    COL_PRIMARY_KEY = 2,
    COL_FOREIGN_KEY = 3,
    COL_NOT_NULL = 4,
    COL_UNIQUE = 5,
    COL_UNDEFINED = 8,
} ColAttr;

typedef enum {
    TYPE_UNDEFINED,
    TYPE_INT,
    TYPE_VARCHAR,
    TYPE_BOOL
} ColType;

typedef enum {
    CMD_UNDEFINED,
    CMD_ERROR,
    CMD_CREATE,
    CMD_INSERT,
    CMD_SELECT,
    CMD_DROP
} CmdType;

/* PAGE */

// unsigned 8-bit integer (== 1 byte)
typedef struct {
  uint8_t data[PAGE_SIZE];
} Page;

typedef struct {
    Page** pages;
    int count;
    int capacity;
} PageDA;

/* TABLE / SCHEMA */

// including tableName since table.col is valid (and necessary in JOIN)
typedef struct {
    char* name;
    ColType type;
    bool attr[8];
    int length;
    char* tableName;
    int schemaIndex;
} Col;

typedef struct {
    Col** cols;
    int count;
    int capacity;
} ColDA;

typedef struct {
    ColDA* colDA;
    size_t rowSize;
    int rowsPerPage;
} TableSchema;

typedef struct {
    char* name;
    PageDA* pageDA;
    int rowCount;
    TableSchema schema;
    int autoIncValue;
} Table;

typedef struct {
    Table** tables;
    int count;
    int capacity;
} TableDA;

/* DATABASE */

typedef struct {
    char* name;
    TableDA* tableDA;
} Database;

/* COMMAND */
/* ROWS AND COLS */

typedef struct {
    union {
        bool boolV;
        int intV;
        char* strV;
    } as;
    ColType type;
} Value;

typedef struct {
    Value** values;
    int count;
    int capacity;
} ValueDA;

typedef struct {
    bool isDeleted;
    ValueDA* valueDA;
} Row;

typedef struct {
    Row** rows;
    int count;
    int capacity;
} RowDA;

/* KEYWORDS */

typedef struct {
    char* tableName;
    Col* colA;
    Col* colB;
    Operator operator;
} J_Clause;

typedef struct {
    Col* col;
    Operator operator;
    char* value;
} W_Clause;

typedef struct {
    ColDA* colDA;
} C_Cmd;

typedef struct {
    ColDA* colDA;
    RowDA* rowsDA;
} I_Cmd;

typedef struct {
    bool isSelAll;
    ColDA* colDA;
    W_Clause* w_clause;
    J_Clause* j_clause;
} S_Cmd;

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

// want to encode into JSON in main function
// to do this need both colDA and rowDA
typedef struct {
    ColDA* colDA;
    RowDA* rowDA;
} SelectResponse;

/* Helpers */

CmdType getCmdType(char* str);
ColType getColType(char* str);
ColAttr getColAttr(char* str);
Operator getOperator(char* str);

/* DATABASE ARRAY FUNCTIONS*/

/* INIT */
TableDA* init_TableDA(int capacity);
ColDA* init_ColDA(int capacity);
RowDA* init_RowDA(int capacity);
ValueDA* init_ValueDA(int capacity);
PageDA* init_PageDA(int capacity);

Command* init_Command(CmdType type);

/* Not sure if these are worthwhile...*/
// CreateCmd* init_CreateCmd();
// InsertCmd* init_InsertCmd();
// SelectCmd* init_SelectCmd();

// Col* init_Col();
// Row* init_Row();
// Value* init_Value();
// Page* init_Page();

/* PUSH */
void push_TableDA(TableDA* da, Table* table);
void push_ColDA(ColDA* da, Col* col);
void push_RowDA(RowDA* da, Row* row);
void push_ValueDA(ValueDA* da, Value* value);
void push_PageDA(PageDA* da, Page* page);

/* FREE */
void free_ValueDA(ValueDA* da);
void free_RowDA(RowDA* da);
void free_ColDA(ColDA* da);
void free_PageDA(PageDA* da);
void free_Table(Table* table);
void free_TableDA(TableDA* da);
void free_W_Clause(W_Clause* w_clause);
void free_S_Cmd(S_Cmd* s_cmd);
void free_I_Cmd(I_Cmd* i_cmd);
void free_C_Cmd(C_Cmd* c_cmd);
void free_Command(Command* cmd);
void free_SelectResponse(SelectResponse* selectResponse);

/* MAKE: HELPERS FOR UNIT TESTS */
Table* make_Table(char* tableName, int colCap, int pageCap);
Row* make_Row(bool isDeleted, ValueDA* valueDA);
Col* make_Col(char* name, ColType type, int length, ColAttr singleAttr);

Value* make_Value(char* strV);
Value* make_IntValue(int intV);
Value* make_BoolValue(bool boolV);

Command* makeCreateCommand(char* tableName, int colCap);
Command* makeInsertCommand(char* tableName, int colCap, int rowCap);
Command* makeSelectCommand(char* tableName);

/* MISC */
Table* findTable(TableDA* tableDA, char* tableName);

#endif
#include "dbstruct.h"

/*

    By and large a bunch of boilerplate functions for dealing with dynamic arrays in the Command struct

*/

/* COMMON-USE HELPER FUNCTIONS */
CmdType getCmdType(char* str) {
    if (strncmp(str, "CREATE", 6) == 0) return CMD_CREATE;
    if (strncmp(str, "INSERT", 6) == 0) return CMD_INSERT;
    if (strncmp(str, "SELECT", 6) == 0) return CMD_SELECT;
    if (strncmp(str, "DROP", 4) == 0) return CMD_DROP;

    return CMD_UNDEFINED;
}

ColType getColType(char* str) {

    if (strncmp(str, "INT", 3) == 0) return TYPE_INT;

    if (strncmp(str, "VARCHAR", 7) == 0) return TYPE_VARCHAR;

    if (strncmp(str, "BOOL", 4) == 0) return TYPE_BOOL;

    return TYPE_UNDEFINED;
}

ColAttr getColAttr(char* str) {
    if (strncmp(str, "AUTO_INCREMENT", 14) == 0) return COL_AUTO_INCREMENT;

    if (strncmp(str, "UNIQUE", 6) == 0) return COL_UNIQUE;

    return COL_UNDEFINED;
}

Operator getOperator(char* str) {
    if (strncmp(str, "=", 1) == 0) return OP_EQ;

    return OP_UNDEFINED;
}

/* DATABASE ARRAY FUNCTIONS */
    /* Pages */
PageDA* initPage_DA(int capacity) {
    PageDA* da = calloc(1, sizeof(PageDA));
    da->capacity = capacity;
    da->count = 0;
    da->pages = calloc(da->capacity, sizeof(Page*));
    return da;
}

void pushPage_DA(PageDA* da, Page* page) {
    if (da->count == da->capacity) {
        int newCapacity = da->capacity * 2;
        da->pages = realloc(da->pages, newCapacity * sizeof(Page*));
        da->capacity = newCapacity;
    }

    da->pages[da->count] = page;
    da->count++;
}

    /* Rows */
RowDA* initRow_DA(int capacity) {
    RowDA* da = malloc(sizeof(RowDA));
    da->capacity = capacity;
    da->count = 0;
    da->rows = calloc(da->capacity, sizeof(Row*));
    return da;
}

void pushRow_DA(RowDA* da, Row* row) {
    if (da->count == da->capacity) {
        int newCapacity = da->capacity * 2;
        da->rows = realloc(da->rows, newCapacity * sizeof(Row*));
        da->capacity = newCapacity;
    }

    da->rows[da->count] = row;
    da->count++;
}

    /* Table */
TableDA* initTable_DA(int capacity) {
    TableDA* da = malloc(sizeof(TableDA));
    da->capacity = capacity;
    da->count = 0;
    da->tables = calloc(da->capacity, sizeof(TableDA));
    return da;
}

void pushTable_DA(TableDA* da, Table* table) {
    if (da->count == da->capacity) {
        int newCapacity = da->capacity * 2;
        da->tables = realloc(da->tables, newCapacity * sizeof(Table*));
        da->capacity = newCapacity;
    }

    da->tables[da->count] = table;
    da->count++;
}

Table* makeTable(char* tableName) {
    Table* table = calloc(1, sizeof(Table));
    table->name = strdup(tableName);
    table->rowCount = 0;
    table->pageDA = initPage_DA(4);
    return table;
}

Table* findTable(TableDA* tableDA, char* tableName) {
    Table* table = NULL;

    for (int i = 0; i < tableDA->count; i++) {
        if (strcmp(tableDA->tables[i]->name, tableName) == 0) {
            table = tableDA->tables[i];
            break;
        }
    }
    return table;
}

/* CREATE COMMAND ARRAY FUNCTIONS */
    /* C_Col */
C_Col_DA* initC_Col_DA(int capacity) {
    C_Col_DA* da = malloc(sizeof(C_Col_DA));
    da->capacity = capacity;
    da->count = 0;
    da->cols = malloc(da->capacity * sizeof(C_Col));
    return da;
}

void pushC_Col_DA(C_Col_DA* da, C_Col col) {
    if (da->count == da->capacity) {
        int newCapacity = da->capacity * 2;
        da->cols = realloc(da->cols, newCapacity * sizeof(C_Col));
        da->capacity = newCapacity;
    }

    da->cols[da->count] = col;
    da->count++;
}

    /* C_ColAttr */
C_ColAttr_DA* initC_ColAttr_DA(int capacity) {
    C_ColAttr_DA* da = malloc(sizeof(C_ColAttr_DA));
    da->capacity = capacity;
    da->count = 0;
    da->colAttrs = malloc(da->capacity * sizeof(ColAttr));
    return da;
}

void pushC_ColAttr_DA(C_ColAttr_DA* da, ColAttr colAttr) {
    if (da->count == da->capacity) {
        int newCapacity = da->capacity * 2;
        da->colAttrs = realloc(da->colAttrs, newCapacity * sizeof(ColAttr));
        da->capacity = newCapacity;
    }

    da->colAttrs[da->count] = colAttr;
    da->count++;
}

/* INSERT COMMAND ARRAY FUNCTIONS */
    /* I_Col */
I_Col_DA* initI_Col_DA(int capacity) {
    I_Col_DA* da = malloc(sizeof(I_Col_DA));
    da->capacity = capacity;
    da->count = 0;
    da->cols = malloc(da->capacity * sizeof(char*));
    return da;
}

void pushI_Col_DA(I_Col_DA* da, char* col) {
    if (da->count == da->capacity) {
        int newCapacity = da->capacity * 2;
        da->cols = realloc(da->cols, newCapacity * sizeof(char*));
        da->capacity = newCapacity;
    }

    da->cols[da->count] = strdup(col);
    da->count++;
}

    /* I_Rows */
I_Rows_DA* initI_Rows_DA(int capacity) {
    I_Rows_DA* da = malloc(sizeof(I_Rows_DA));
    da->capacity = capacity;
    da->count = 0;
    da->rows = malloc(da->capacity * sizeof(I_Row));
    return da;
}

void pushI_Rows_DA(I_Rows_DA* da, I_Row row) {
    if (da->count == da->capacity) {
        int newCapacity = da->capacity * 2;
        da->rows = realloc(da->rows, newCapacity * sizeof(I_Row));
        da->capacity = newCapacity;
    }

    da->rows[da->count] = row;
    da->count++;
}

    /* I_Values */
I_Values_DA* initI_Values_DA(int capacity) {
    I_Values_DA* da = malloc(sizeof(I_Values_DA));
    da->capacity = capacity;
    da->count = 0;
    da->values = malloc(da->capacity * sizeof(char*));
    return da;
}

void pushI_Values_DA(I_Values_DA* da, char* value) {
    if (da->count == da->capacity) {
        int newCapacity = da->capacity * 2;
        da->values = realloc(da->values, newCapacity * sizeof(char*));
        da->capacity = newCapacity;
    }

    da->values[da->count] = value;
    da->count++;
}

/* SELECT COMMAND ARRAY FUNCTIONS */
    /* S_Col */
S_Col_DA* initS_Col_DA(int capacity) {
    S_Col_DA* da = malloc(sizeof(S_Col_DA));
    da->capacity = capacity;
    da->count = 0;
    da->cols = malloc(da->capacity * sizeof(char*));
    return da;
}

void pushS_Col_DA(S_Col_DA* da, char* col) {
    if (da->count == da->capacity) {
        int newCapacity = da->capacity * 2;
        da->cols = realloc(da->cols, newCapacity * sizeof(char*));
        da->capacity = newCapacity;
    }

    da->cols[da->count] = strdup(col);
    da->count++;
}

/* COMMAND FREEING CHAIN */

/* - CREATE */
void freeC_ColAttr_DA(C_ColAttr_DA* da) {
    free(da->colAttrs);
    free(da);
}

void freeC_Col(C_Col* col) {
    free(col->colName);
    if (col->colAttrDA) {
        freeC_ColAttr_DA(col->colAttrDA);
    }
}

void freeC_Col_DA(C_Col_DA* da) {
    for (int i = 0; i < da->count; i++) {
        freeC_Col(&da->cols[i]);
    }
    free(da->cols);
    free(da);
}

void freeC_Cmd(C_Cmd* create) {
    if (create->colDA) {
        freeC_Col_DA;
    }
    free(create);
}

/* - INSERT */
void freeI_Values_DA(I_Values_DA* da) {
    for (int i = 0; i < da->count; i++) {
        free(da->values[i]);
    }
    free(da->values);
    free(da);
}

void freeI_Row(I_Row* row) {

    if (row->valuesDA) {
        freeI_Values_DA(row->valuesDA);
    }    
}

void freeI_Rows_DA(I_Rows_DA* da) {
    for (int i = 0; i < da->count; i++) {
        freeI_Row(&da->rows[i]);
    }
    free(da->rows);
    free(da);
}

void freeI_Col_DA(I_Col_DA* da) {
    for (int i = 0; i < da->count; i++) {
        free(da->cols[i]);
    }
    free(da->cols);
    free(da);
}

void freeI_Cmd(I_Cmd* insert) {
    if (insert->colDA) {
        freeI_Col_DA(insert->colDA);
    }
    if (insert->rowsDA) {
        freeI_Rows_DA(insert->rowsDA);
    }
    free(insert);
}

/* - SELECT */

void freeS_Col_DA(S_Col_DA* da) {
    for (int i = 0; i < da->count; i++) {
        free(da->cols[i]);
    }
    free(da->cols);
    free(da);
}

void freeS_Cmd(S_Cmd* select) {
    if (select->colDA) {
        freeS_Col_DA(select->colDA);
    }
    free(select);
}

void freeCommand(Command* cmd) {
    if (cmd->tableName) free(cmd->tableName);
    if (cmd->errMsg) free(cmd->errMsg);
    switch (cmd->type) {
        case CMD_CREATE:
            freeC_Cmd(cmd->as.create);
            break;
        case CMD_INSERT:
            freeI_Cmd(cmd->as.insert);
            break;
        case CMD_SELECT:
            freeS_Cmd(cmd->as.select);
            break;
    }
    free(cmd);
}
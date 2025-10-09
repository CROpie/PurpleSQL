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

/* INIT */
/* Dynamic Arrays */
TableDA* init_TableDA(int capacity) {
    TableDA* da = calloc(1, sizeof(TableDA));
    da->capacity = capacity;
    da->count = 0;
    da->tables = calloc(da->capacity, sizeof(Table*));
    return da;
}

ColDA* init_ColDA(int capacity) {
    ColDA* da = calloc(1, sizeof(ColDA));
    da->capacity = capacity;
    da->count = 0;
    da->cols = calloc(da->capacity, sizeof(Col*));
    return da;
}

RowDA* init_RowDA(int capacity) {
    RowDA* da = calloc(1, sizeof(RowDA));
    da->capacity = capacity;
    da->count = 0;
    da->rows = calloc(da->capacity, sizeof(Row*));
    return da;
}

ValueDA* init_ValueDA(int capacity) {
    ValueDA* da = calloc(1, sizeof(ValueDA));
    da->capacity = capacity;
    da->count = 0;
    da->values = calloc(da->capacity, sizeof(Value*));
    return da;
}

PageDA* init_PageDA(int capacity) {
    PageDA* da = calloc(1, sizeof(PageDA));
    da->capacity = capacity;
    da->count = 0;
    da->pages = calloc(da->capacity, sizeof(Page*));
    return da;
}

/* Items */

Command* init_Command(CmdType type) {
    Command* command = calloc(1, sizeof(Command));
    command->type = type;
    return command;
}

Table* init_Table(char* tableName) {
    Table* table = calloc(1, sizeof(Table));
    table->name = strdup(tableName);
    return table;
}

/* PUSH */
void push_TableDA(TableDA* da, Table* table) {
    if (da->count == da->capacity) {
        int newCapacity = da->capacity * 2;
        da->tables = realloc(da->tables, newCapacity * sizeof(Table*));
        da->capacity = newCapacity;
    }

    da->tables[da->count] = table;
    da->count++;
}

void push_ColDA(ColDA* da, Col* col) {
    if (da->count == da->capacity) {
        int newCapacity = da->capacity * 2;
        da->cols = realloc(da->cols, newCapacity * sizeof(Col*));
        da->capacity = newCapacity;
    }

    da->cols[da->count] = col;
    da->count++;
}

void push_RowDA(RowDA* da, Row* row) {
    if (da->count == da->capacity) {
        int newCapacity = da->capacity * 2;
        da->rows = realloc(da->rows, newCapacity * sizeof(Row*));
        da->capacity = newCapacity;
    }

    da->rows[da->count] = row;
    da->count++;
}

void push_ValueDA(ValueDA* da, Value* value) {
    if (da->count == da->capacity) {
        int newCapacity = da->capacity * 2;
        da->values = realloc(da->values, newCapacity * sizeof(Value*));
        da->capacity = newCapacity;
    }

    da->values[da->count] = value;
    da->count++;
}

void push_PageDA(PageDA* da, Page* page) {
    if (da->count == da->capacity) {
        int newCapacity = da->capacity * 2;
        da->pages = realloc(da->pages, newCapacity * sizeof(Page*));
        da->capacity = newCapacity;
    }

    da->pages[da->count] = page;
    da->count++;
}

/* FREE */
// void free_TableDA(TableDA* da);

// void free_ColDA(ColDA* da);

// void free_RowDA(RowDA* da);

// void free_ValueDA(ValueDA* da);

// void free_PageDA(PageDA* da);

// void freeCommand(Command* cmd);

/* MAKE: HELPERS FOR UNIT TESTS */
Table* make_Table(char* tableName) {
    Table* table = calloc(1, sizeof(Table));
    table->name = strdup(tableName);
    table->rowCount = 0;
    table->pageDA = init_PageDA(4);
    return table;
}

Col* make_Col(char* name, ColType type) {
    Col* col = calloc(1, sizeof(Col));
    col->name = strdup(name);
    col->type = type;
    return col;
}

Row* make_Row(bool isDeleted, ValueDA* valueDA) {
    Row* row = calloc(1, sizeof(Row));
    row->isDeleted = isDeleted;
    row->valueDA = valueDA;
    return row;
}

Value* make_Value(char* strV) {
    Value* value = calloc(1, sizeof(Value));
    value->as.strV = strdup(strV);
    return value;
}

Value* make_IntValue(int intV) {
    Value* value = calloc(1, sizeof(Value));
    value->as.intV = intV;
    return value;
}

Value* make_BoolValue(bool boolV) {
    Value* value = calloc(1, sizeof(Value));
    value->as.boolV = boolV;
    return value;
}

Command* makeCreateCommand(char* tableName) {
    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_CREATE;
    cmd->tableName = strdup(tableName);
    cmd->as.create = calloc(1, sizeof(C_Cmd));
    return cmd;
}

Command* makeInsertCommand(char* tableName) {
    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_INSERT;
    cmd->tableName = strdup(tableName);
    cmd->as.insert = calloc(1, sizeof(I_Cmd));
    return cmd;
}

Command* makeSelectCommand(char* tableName) {
    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_INSERT;
    cmd->tableName = strdup(tableName);
    cmd->as.select = calloc(1, sizeof(S_Cmd));
    return cmd;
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
void freeCommand(Command* cmd) {
    return;
}

// void freeCommand(Command* cmd) {
//     if (cmd->tableName) free(cmd->tableName);
//     if (cmd->errMsg) free(cmd->errMsg);
//     switch (cmd->type) {
//         case CMD_CREATE:
//             freeC_Cmd(cmd->as.create);
//             break;
//         case CMD_INSERT:
//             freeI_Cmd(cmd->as.insert);
//             break;
//         case CMD_SELECT:
//             freeS_Cmd(cmd->as.select);
//             break;
//     }
//     free(cmd);
// }
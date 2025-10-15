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
Table* make_Table(char* tableName, int colCap, int pageCap) {
    Table* table = calloc(1, sizeof(Table));
    table->name = strdup(tableName);
    table->rowCount = 0;
    table->schema.colDA = init_ColDA(colCap);
    table->pageDA = init_PageDA(pageCap);
    table->autoIncValue = 0;
    return table;
}

Col* make_Col(char* name, ColType type, int length, ColAttr singleAttr) {
    Col* col = calloc(1, sizeof(Col));
    col->name = strdup(name);
    col->type = type;
    col->length = length;
    col->attr[singleAttr] = true;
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
    value->type = TYPE_VARCHAR;
    return value;
}

Value* make_IntValue(int intV) {
    Value* value = calloc(1, sizeof(Value));
    value->as.intV = intV;
    value->type = TYPE_INT;
    return value;
}

Value* make_BoolValue(bool boolV) {
    Value* value = calloc(1, sizeof(Value));
    value->as.boolV = boolV;
    value->type = TYPE_BOOL;
    return value;
}

Command* makeCreateCommand(char* tableName, int colCap) {
    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_CREATE;
    cmd->tableName = strdup(tableName);
    cmd->as.create = calloc(1, sizeof(C_Cmd));
    cmd->as.create->colDA = init_ColDA(colCap);
    return cmd;
}

Command* makeInsertCommand(char* tableName, int colCap, int rowCap) {
    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_INSERT;
    cmd->tableName = strdup(tableName);
    cmd->as.insert = calloc(1, sizeof(I_Cmd));
    cmd->as.insert->colDA = init_ColDA(colCap);
    cmd->as.insert->rowsDA = init_RowDA(rowCap);
    return cmd;
}

Command* makeSelectCommand(char* tableName) {
    Command* cmd = calloc(1, sizeof(Command));
    cmd->type = CMD_SELECT;
    cmd->tableName = strdup(tableName);
    cmd->as.select = calloc(1, sizeof(S_Cmd));
    cmd->as.select->colDA = NULL;
    cmd->as.select->w_clause = NULL;
    cmd->as.select->j_clause = NULL;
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

void free_ValueDA(ValueDA* da) {
    for (int i = 0; i < da->count; i++) {
        
        if (da->values[i]->type == TYPE_VARCHAR) {
            free (da->values[i]->as.strV);
        }
        free(da->values[i]);
    }
    free(da->values);
    free(da);
}

void free_RowDA(RowDA* da) {
    for (int i = 0; i < da->count; i++) {
        free_ValueDA(da->rows[i]->valueDA);
        free(da->rows[i]);
    }
    free(da->rows);
    free(da);
}

void free_ColDA(ColDA* da) {
    for (int i = 0; i < da->count; i++) {
        free(da->cols[i]->name);
        free(da->cols[i]);
    }
    free(da->cols);
    free(da);
}

void free_PageDA(PageDA* da) {
    for (int i = 0; i < da->count; i++) {
        free(da->pages[i]);
    }
    free(da->pages);
    free(da);
}

void free_Table(Table* table) {
    free_PageDA(table->pageDA);
    free_ColDA(table->schema.colDA);
    free(table->name);
    free(table);
}

void free_TableDA(TableDA* da) {
    for (int i = 0; i < da->count; i++) {
        free_Table(da->tables[i]);
    }
    free(da);
}

void free_W_Clause(W_Clause* w_clause) {
    free(w_clause->colName);
    free(w_clause->value);
    free(w_clause);
}

void free_S_Cmd(S_Cmd* s_cmd) {
    if (s_cmd->colDA) free_ColDA(s_cmd->colDA);

    if (s_cmd->w_clause) free_W_Clause(s_cmd->w_clause);
    free(s_cmd);
}

void free_I_Cmd(I_Cmd* i_cmd) {
    free_ColDA(i_cmd->colDA);
    free_RowDA(i_cmd->rowsDA);
    free(i_cmd);
}

void free_C_Cmd(C_Cmd* c_cmd) {
    free_ColDA(c_cmd->colDA);
    free(c_cmd);
}

void free_Command(Command* cmd) {
    if (cmd->tableName) free(cmd->tableName);
    if (cmd->errMsg) free(cmd->errMsg);
    switch (cmd->type) {
        case CMD_CREATE:
            free_C_Cmd(cmd->as.create);
            break;
        case CMD_INSERT:
            free_I_Cmd(cmd->as.insert);
            break;
        case CMD_SELECT:
            free_S_Cmd(cmd->as.select);
            break;
    }
    free(cmd);
}

// note: selectResponse->colDA will be freed when freeing Command
void free_SelectResponse(SelectResponse* selectResponse) {
    free_RowDA(selectResponse->rowDA);
    free(selectResponse);
}
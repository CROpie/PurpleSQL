#include "parser.h"


/*
    Split tableName.columnName into parts if present, otherwise just take name
*/
Col* parseColumn(char* token) {

    Col* col = calloc(1, sizeof(Col));
    col->type = CMD_UNDEFINED;

    char* dot = strchr(token, '.');

    if (dot) {
        *dot = '\0';
        col->tableName = strdup(token);
        col->name = strdup(dot + 1);
    } else {
        col->name = strdup(token);
        col->tableName = NULL;
    }

    return col;
}

    char* name;
    ColType type;
    bool attr[8];
    int length;
    char* tableName;

/*
    If the type has a standard length, return that
    If it is VARCHAR, extract the value from the token and return it as an int
    -1 for errors
*/
int determineColLength(ColType type, char* token) {
    int size;
    switch (type) {
        case TYPE_BOOL:
            size = sizeof(bool);
            break;
        case TYPE_INT:
            size = sizeof(int);
            break;
        case TYPE_VARCHAR:
            size = extractSizeAsInt(token);
            break;
    }
    return size;
}

void createTableAlgo(TokenArray* arr, Command* command) {
    C_Cmd* cmd = calloc(1, sizeof(C_Cmd));

    if (strncmp(arr->tokens[1], "TABLE", 5) != 0) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("Syntax error");
        return;
    }

    if (!arr->tokens[2]) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("No table name entered");
        return;
    }

    if (!arr->tokens[3]) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("No column definitions entered");
        return;
    }

    command->tableName = strdup(arr->tokens[2]);
    command->as.create = cmd;

    cmd->colDA = init_ColDA(4);

    TokenArray* parTokens = tokenizeInnerParens(arr->tokens[3]);
    int i = 0;
    while (parTokens->tokens[i]) {

        Col* col = calloc(1, sizeof(Col));

        col->name = strdup(parTokens->tokens[i]);
        col->tableName = NULL;
        i++;

        if (!parTokens->tokens[i]) {
            command->type = CMD_ERROR;
            command->errMsg = strdup("No column type entered");
            return;
        }

        ColType colType = getColType(parTokens->tokens[i]);

        if (colType == TYPE_UNDEFINED) {
            command->type = CMD_ERROR;
            command->errMsg = strdup("Unknown column type entered");
            return;
        }

        int length = determineColLength(colType, parTokens->tokens[i]);

        // currently only possible error is during VARCHAR parsing
        if (length == -1) {
            command->type = CMD_ERROR;
            command->errMsg = strdup("Syntax error in VARCHAR");
            return;
        }

        col->type = colType;
        col->length = length;
        i++;

        // no attributes & final column
        if (!parTokens->tokens[i]) {
            push_ColDA(cmd->colDA, col);
            break;
        }

        // no attributes & not final column
        if (parTokens->tokens[i][0] == ',') {
            push_ColDA(cmd->colDA, col);
            i++;
            continue;
        }

        // column has attributes

        while (parTokens->tokens[i][0] != ',') {
            ColAttr colAttr = getColAttr(parTokens->tokens[i]);

            if (colAttr == COL_UNDEFINED) {
                command->type = CMD_ERROR;
                command->errMsg = strdup("Unknown column attribute entered");
                return;
            }
            col->attr[colAttr] = true;
            i++;
        }
        push_ColDA(cmd->colDA, col);
        i++;
    }
}

void insertIntoAlgo(TokenArray* arr, Command* command) {
    I_Cmd* cmd = calloc(1, sizeof(I_Cmd));

    if (!arr->tokens[1] || strncmp(arr->tokens[1], "INTO", 4) != 0) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("Syntax error");
        return;
    }

    if (!arr->tokens[2]) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("No table name entered");
        return;
    }

    if (!arr->tokens[3]) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("No column names entered");
        return;
    }

    if (!arr->tokens[4] || strncmp(arr->tokens[4], "VALUES", 6) != 0) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("Syntax error");
        return;
    }

    if (!arr->tokens[5]) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("No rows entered");
        return;
    }

    command->tableName = strdup(arr->tokens[2]);
    command->as.insert = cmd;

    cmd->colDA = init_ColDA(4);

    TokenArray* colTokens = tokenizeInnerParens(arr->tokens[3]);
    for (int i = 0; i < colTokens->tokenCount; i++) {
        if (colTokens->tokens[i][0] == ',') continue;
        Col* col = calloc(1, sizeof(Col));
        col->name = strdup(colTokens->tokens[i]);

        push_ColDA(cmd->colDA, col);
    }

    cmd->rowsDA = init_RowDA(4);

    int i = 5;

    while (arr->tokens[i] && i < arr->tokenCount) {
        TokenArray* rowTokens = tokenizeInnerParens(arr->tokens[i]);

        Row* row = calloc(1, sizeof(Row));
        row->isDeleted = false;
        row->valueDA = init_ValueDA(4);

        for (int j = 0; j < rowTokens->tokenCount; j++) {
            if (rowTokens->tokens[j][0] == ',') continue;
            Value* value = calloc(1, sizeof(Value));
            value->as.strV = strdup(rowTokens->tokens[j]);
            push_ValueDA(row->valueDA, value);
        }

        push_RowDA(cmd->rowsDA, row);
        i++;
    }
}

void selectWhereAlgo(TokenArray* arr, Command* command) {
    S_Cmd* cmd = calloc(1, sizeof(S_Cmd));
    command->as.select = cmd;
    cmd->w_clause = NULL;
    cmd->j_clause = NULL;

    if (!arr->tokens[1]) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("Syntax error");
        return;
    }

    int i = 1;

    if (strncmp(arr->tokens[1], "*", 1) == 0) {
        cmd->isSelAll = true;
        i++;
    } else {
        cmd->isSelAll = false;

        cmd->colDA = init_ColDA(4);

        while (arr->tokens[i] && strncmp(arr->tokens[i], "FROM", 4) != 0) {

            if (arr->tokens[i][0] == ',') {
                i++;
                continue;
            }
            Col* col = parseColumn(arr->tokens[i]);
            push_ColDA(cmd->colDA, col);
            i++;
        }
    }

    if (!arr->tokens[i] || strncmp(arr->tokens[i], "FROM", 4) != 0) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("Syntax error");
        return;
    }
    i++;

    if (!arr->tokens[i]) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("No table name entered");
        return;
    }

    command->tableName = strdup(arr->tokens[i]);

    i++;

    // No clause (join / where)
    if (!arr->tokens[i]) {
        command->as.select->w_clause = NULL;
        return;
    };

    // create JOIN clause
    if (strncmp(arr->tokens[i], "JOIN", 4) == 0) {
        i++;

        // validate sufficient tokens for JOIN
        if (!arr->tokens[i + 4]) {
            command->type = CMD_ERROR;
            command->errMsg = strdup("Syntax error in JOIN");
            return;
        }

        cmd->j_clause = calloc(1, sizeof(J_Clause));

        cmd->j_clause->tableName = strdup(arr->tokens[i]);
        i++;

        if (strncmp(arr->tokens[i], "ON", 2) != 0) {
            command->type = CMD_ERROR;
            command->errMsg = strdup("Syntax error");
            return;
        }
        i++;

        cmd->j_clause->colA = parseColumn(arr->tokens[i]);
        // if (!cmd->j_clause->colA) {
        //     command->type = CMD_ERROR;
        //     command->errMsg = strdup("Syntax error: first JOIN column missing dot");
        //     return;
        // };
        i++;

        cmd->j_clause->operator = getOperator(arr->tokens[i]);

        if (cmd->j_clause->operator == OP_UNDEFINED) {
            command->type = CMD_ERROR;
            command->errMsg = strdup("Syntax error in JOIN operator");
            return;
        }
        i++;

        cmd->j_clause->colB = parseColumn(arr->tokens[i]);
        // if (!cmd->j_clause->colB) {
        //     command->type = CMD_ERROR;
        //     command->errMsg = strdup("Syntax error: second JOIN column missing dot");
        //     return;
        // };

        i++;
        // no WHERE clause after JOIN
        if (!arr->tokens[i]) {
            // command->as.select->w_clause = NULL;
            return;
        };
    }

    // create WHERE clause
    if (strncmp(arr->tokens[i], "WHERE", 5) != 0) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("Syntax error");
        return;
    }
    i++;

    if (!arr->tokens[i]) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("No WHERE column name entered");
        return;
    }

    if (!arr->tokens[i + 1]) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("No WHERE operator entered");
        return;
    }

    if (!arr->tokens[i + 2]) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("No WHERE value entered");
        return;
    }

    cmd->w_clause = calloc(1, sizeof(W_Clause));

    cmd->w_clause->col = parseColumn(arr->tokens[i]);
    cmd->w_clause->operator = getOperator(arr->tokens[i + 1]);
    cmd->w_clause->value = strdup(arr->tokens[i + 2]);
}

void dropTableAlgo(TokenArray* arr, Command* command) {
    if (strncmp(arr->tokens[1], "TABLE", 5) != 0) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("Syntax error");
        return;
    }

    if (!arr->tokens[2]) {
        command->type = CMD_ERROR;
        command->errMsg = strdup("No table name entered");
        return;
    }

    command->tableName = strdup(arr->tokens[2]);
}

/* MAIN FUNCTION */
Command* parseTokenizedSql(TokenArray* arr) {

    Command* command = calloc(1, sizeof(Command));

    command->type = getCmdType(arr->tokens[0]);

    switch (command->type) {
        case CMD_CREATE:
            createTableAlgo(arr, command);
            break;
        case CMD_INSERT:
            insertIntoAlgo(arr, command);
            break;
        case CMD_SELECT:
            selectWhereAlgo(arr, command);
            break;
        case CMD_DROP:
            dropTableAlgo(arr, command);
            break;
    }

    return command;
}
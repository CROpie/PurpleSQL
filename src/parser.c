#include "parser.h"

void createTableAlgo(TokenArray* arr, Command* command) {
    C_Cmd* cmd = malloc(sizeof(C_Cmd));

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

    cmd->colDA = initC_Col_DA(4);

    TokenArray* parTokens = tokenizeInnerParens(arr->tokens[3]);
    int i = 0;
    while (parTokens->tokens[i]) {

        C_Col col;

        col.colName = strdup(parTokens->tokens[i]);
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

        col.colType = colType;
        i++;

        // no attributes & final column
        if (!parTokens->tokens[i]) {
            pushC_Col_DA(cmd->colDA, col);
            break;
        }

        // no attributes & not final column
        if (parTokens->tokens[i][0] == ',') {
            pushC_Col_DA(cmd->colDA, col);
            i++;
            continue;
        }

        // column has attributes
        col.colAttrDA = initC_ColAttr_DA(4);

        while (parTokens->tokens[i][0] != ',') {
            ColAttr colAttr = getColAttr(parTokens->tokens[i]);

            if (colAttr == COL_UNDEFINED) {
                command->type = CMD_ERROR;
                command->errMsg = strdup("Unknown column attribute entered");
                return;
            }

            pushC_ColAttr_DA(col.colAttrDA, getColAttr(parTokens->tokens[i]));
            i++;
        }
        pushC_Col_DA(cmd->colDA, col);
        i++;
    }
}

void insertIntoAlgo(TokenArray* arr, Command* command) {
    I_Cmd* cmd = malloc(sizeof(I_Cmd));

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

    cmd->colDA = initI_Col_DA(4);

    TokenArray* colTokens = tokenizeInnerParens(arr->tokens[3]);
    for (int i = 0; i < colTokens->tokenCount; i++) {
        if (colTokens->tokens[i][0] == ',') continue;

        pushI_Col_DA(cmd->colDA, colTokens->tokens[i]);
    }

    cmd->rowsDA = initI_Rows_DA(4);

    int i = 5;

    while (arr->tokens[i]) {
        TokenArray* rowTokens = tokenizeInnerParens(arr->tokens[i]);

        I_Row i_row;

        i_row.valuesDA = initI_Values_DA(4);

        for (int j = 0; j < rowTokens->tokenCount; j++) {
            if (rowTokens->tokens[j][0] == ',') continue;
            pushI_Values_DA(i_row.valuesDA, rowTokens->tokens[j]);
        }

        pushI_Rows_DA(cmd->rowsDA, i_row);
        i++;
    }
}

void selectWhereAlgo(TokenArray* arr, Command* command) {
    S_Cmd* cmd = malloc(sizeof(S_Cmd));
    command->as.select = cmd;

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

        cmd->colDA = initS_Col_DA(4);

        while (arr->tokens[i] && strncmp(arr->tokens[i], "FROM", 4) != 0) {

            if (arr->tokens[i][0] == ',') {
                i++;
                continue;
            }

            pushS_Col_DA(cmd->colDA, arr->tokens[i]);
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

    // No where clause
    if (!arr->tokens[i]) return;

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

    cmd->w_clause = malloc(sizeof(W_Clause));

    cmd->w_clause->colName = strdup(arr->tokens[i]);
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
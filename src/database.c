#include "database.h"

/*
    command structs should already be validated by the parser
    these function will only perform additional validations that require knowledge of table schema
*/

// Will be updated to read page from memory. For now, create a new page if not exist
Page* lazyLoadPage(Table* table, int rowIndex) {
    // int pageNumber = table->rowCount / rowIndex;
    int pageNumber = rowIndex / table->schema.rowsPerPage;

    // if page hasn't been created yet, add a new page to array and return the blank page
    if (pageNumber == table->pageDA->count) {
        Page* page = calloc(1, sizeof(Page));
        pushPage_DA(table->pageDA, page);
        return page;
    }

    // if page is already open in memory, return it
    if (table->pageDA->pages[pageNumber]) {
        return table->pageDA->pages[pageNumber];
    }

    // if page should exist but isn't in memory, load it from file
    return loadPage(table->name, pageNumber);
}

// get only a subset of rows from DB
// this function will not work if there is a WHERE clause
// because WHERE needs to run after row is deserialized but before columns are filtered
Row* deserializeRowFromPageByCol(Table* table, Command* command, int rowIndex, int* colMap) {

    S_Col_DA* colDA = command->as.select->colDA; // shorthand

    Row* row = calloc(1, sizeof(Row));
    row->values = calloc(colDA->count, sizeof(Value));
    
    Page* page = lazyLoadPage(table, rowIndex);

    int rowOffset = rowIndex % table->schema.rowsPerPage;
    size_t offset = rowOffset * table->schema.rowSize;

    memcpy(&row->isDeleted, &page->data[offset], sizeof(bool));
    offset += sizeof(bool);

    for (int i = 0; i < table->schema.colCount; i++) {

        int cmdColIndex = colMap[i];

        // even if this particular column hasn't been selected, still need to increase offset by a differing amount
        bool isInclude = cmdColIndex == -1 ? false : true;

        switch (table->schema.colDefs[i].type) {
            case TYPE_INT:
                if (isInclude) {
                    memcpy(&row->values[cmdColIndex].as.intV, &page->data[offset], sizeof(int));
                }
                offset += sizeof(int);
                break;
            case TYPE_BOOL:
                if (isInclude) {
                    memcpy(&row->values[cmdColIndex].as.boolV, &page->data[offset], sizeof(bool));
                }
                offset += sizeof(bool);
                break;
            case TYPE_VARCHAR:
                if (isInclude) {
                    row->values[cmdColIndex].as.strV = calloc(1, VARCHAR);
                    memcpy(row->values[cmdColIndex].as.strV, &page->data[offset], VARCHAR);
                }
                offset += VARCHAR;
                break;
        }
    }
    return row;
}

// get all rows from DB
// used if there is a WHERE clause to deal with
Row* deserializeRowFromPage(Table* table, int rowIndex) {

    Row* row = calloc(1, sizeof(Row));
    row->values = calloc(table->schema.colCount, sizeof(Value));
    
    Page* page = lazyLoadPage(table, rowIndex);

    int rowOffset = rowIndex % table->schema.rowsPerPage;
    size_t offset = rowOffset * table->schema.rowSize;

    memcpy(&row->isDeleted, &page->data[offset], sizeof(bool));
    offset += sizeof(bool);

    for (int i = 0; i < table->schema.colCount; i++) {

        switch (table->schema.colDefs[i].type) {
            case TYPE_INT:
                memcpy(&row->values[i].as.intV, &page->data[offset], sizeof(int));
                offset += sizeof(int);
                break;
            case TYPE_BOOL:
                memcpy(&row->values[i].as.boolV, &page->data[offset], sizeof(bool));
                offset += sizeof(bool);
                break;
            case TYPE_VARCHAR:
                row->values[i].as.strV = calloc(1, VARCHAR);
                memcpy(row->values[i].as.strV, &page->data[offset], VARCHAR);
                offset += VARCHAR;
                break;
        }
    }
    return row;
}

void serializeRowToPage(Table* table, Page* page, Row* row) {

    int rowOffset = table->rowCount % table->schema.rowsPerPage;

    size_t offset = rowOffset * table->schema.rowSize;

    memcpy(&page->data[offset], &row->isDeleted, sizeof(bool));
    offset += sizeof(bool);

    for (int i = 0; i < table->schema.colCount; i++) {

        switch (table->schema.colDefs[i].type) {
            case TYPE_INT:
                memcpy(&page->data[offset], &row->values[i].as.intV, sizeof(int));
                offset += sizeof(int);
                break;
            case TYPE_BOOL:
                memcpy(&page->data[offset], &row->values[i].as.boolV, sizeof(bool));
                offset += sizeof(bool);
                break;
            case TYPE_VARCHAR:
                memcpy(&page->data[offset], row->values[i].as.strV, VARCHAR);
                offset += VARCHAR;
                break;
        }
    }
}

/*
    CREATE TABLE
*/

size_t calcRowMetadataSize() {
    size_t rowMetadataSize = 0;
    rowMetadataSize += sizeof(bool); // isDeleted

    return rowMetadataSize;
}

/* Could perform this during col iteration in createTable(), want to keep it separate */
size_t calcRowValuesSize(TableSchema* schema) {
    size_t rowValuesSize = 0;
    for (int i = 0; i < schema->colCount; i++) {
        switch (schema->colDefs[i].type) {
            case TYPE_BOOL:
                rowValuesSize += sizeof(bool);
                break;
            case TYPE_INT:
                rowValuesSize += sizeof(int);
                break;
            case TYPE_VARCHAR:
                rowValuesSize += VARCHAR;
                break;
        }
    }
    return rowValuesSize;
}

ColDef* generateColumnDefinitions(Command* command) {
    C_Cmd* create = command->as.create; //shorthand

    ColDef* colDefs = calloc(create->colDA->count, sizeof(ColDef));
    for (int i = 0; i < create->colDA->count; i++) {
        C_Col col = create->colDA->cols[i];

        // update to dynamic message $MAX characters
        if (strlen(col.colName) > MAX_COL_NAME) {
            command->errMsg = strdup("column name is too long");
            command->type = CMD_ERROR;
            return NULL;
        }

        ColDef colDef;

        // strncpy not strdup to copy from char* to char[32]
        strncpy(colDef.name, col.colName, sizeof(colDef.name));
        colDef.name[MAX_COL_NAME + 1] = '\0';

        colDef.type = col.colType;

        // deal with column attributes
        // for (int j = 0; j < col.colAttrDA->count; j++) {}

        colDefs[i] = colDef;
    }
    return colDefs;
}

Table* initTable(Command* command) {
    C_Cmd* create = command->as.create; //shorthand

    Table* table = calloc(1, sizeof(Table));
    table->name = strdup(command->tableName);
    table->schema.colCount = create->colDA->count;
    table->schema.colDefs = calloc(create->colDA->count, sizeof(ColDef));
    return table;
}

bool validateCreate(TableDA* tableDA, Command* command) {
    // Validation: Duplicate Table Name
    for (int i = 0; i < tableDA->count; i++) {
        if (strcmp(tableDA->tables[i]->name, command->tableName) == 0) {
            command->errMsg = strdup("table already exists");
            command->type = CMD_ERROR;
            return false;
        }
    }

    // Validation: Table Name Length
    if (strlen(command->tableName) > MAX_TABLE_NAME) {
        command->errMsg = strdup("table name is too long");
        command->type = CMD_ERROR;
        return NULL;
    }

    return true;
}

Table* createTable(TableDA* tableDA, Command* command) {

    if (!validateCreate(tableDA, command)) return NULL;

    Table* table = initTable(command);

    table->schema.colDefs = generateColumnDefinitions(command);
    if (!table->schema.colDefs) return NULL;

    table->pageDA = initPage_DA(1);

    size_t rowSize = calcRowValuesSize(&table->schema) + calcRowMetadataSize();

    table->schema.rowSize = rowSize;
    table->schema.rowsPerPage = PAGE_SIZE / rowSize;

    return table;
}

/*
    INSERT INTO
*/

void insertRowsIntoPages(Table* table, Command* command, Row* rows) {
    I_Rows_DA* i_Rows_DA = command->as.insert->rowsDA; // shorthand

    // rows -> table->page[DATA]
    for (int i = 0; i < i_Rows_DA->count; i++) {

        // load page from disk into memory or create a blank page 
        Page* currentPage = lazyLoadPage(table, table->rowCount);

        serializeRowToPage(table, currentPage, &rows[i]);
        table->rowCount++;
    }

    for (int i = 0; i < table->pageDA->count; i++) {
        savePage(table->pageDA->pages[i], table->name, i);
    }
}

Row* rowStructsFromInsertCmd(Table* table, Command* command, int* colMap) {
    I_Rows_DA* i_Rows_DA = command->as.insert->rowsDA; // shorthand

    // create array of N row structs
    Row* rows = calloc(i_Rows_DA->count, sizeof(Row));
    
    // iterate through insert rows
    for (int i = 0; i < i_Rows_DA->count; i++) {

        Value* values = calloc(table->schema.colCount, sizeof(Value));

        rows[i].isDeleted = false;

        // iterate through schema cols
        for (int j = 0; j < table->schema.colCount; j++) {

            int mappedIndex = colMap[j];

            // if value is null, and not AUTO_INCREMENT, throw an error. No nulls allowed at this stage
            if (mappedIndex == -1) {
                command->errMsg = strdup("AUTO_INCREMENT hasn't been implemented yet");
                command->type = CMD_ERROR;
                return NULL;
            }

            char* rawValue = i_Rows_DA->rows[i].valuesDA->values[mappedIndex];

            if (!rawValue) {
                command->errMsg = strdup("no value for a particular column");
                command->type = CMD_ERROR;
                return NULL;
            }
            
            // coerce value from string into correct type
            switch (table->schema.colDefs[j].type) {
                case TYPE_INT:
                    char* endptr;
                    int val = (int) strtol(rawValue, &endptr, 10);
                    if (*endptr != '\0') {
                        command->errMsg = strdup("int column has non-int value");
                        command->type = CMD_ERROR;
                    } else {
                        values[j].as.intV = val;
                    }
                    break;

                case TYPE_BOOL:
                    if (strcmp(rawValue, "true") == 0) {
                        values[j].as.boolV = true;
                    } else if (strcmp(rawValue, "false") == 0) {
                        values[j].as.boolV = false;
                    } else {
                        command->errMsg = strdup("bool column has non-bool value");
                        command->type = CMD_ERROR;
                    }
                    break;

                case TYPE_VARCHAR:
                    if (strlen(rawValue) >= VARCHAR) {
                        command->errMsg = strdup("string is too long");
                        command->type = CMD_ERROR;
                    } else {
                        // strdup will choose the 'correct' length - not the length of VARCHAR, leading to garbage values in Page
                        // values[j].as.strV = strdup(rawValue);
                        values[j].as.strV = calloc(1, VARCHAR);
                        strncpy(values[j].as.strV, rawValue, VARCHAR - 1);
                    }
                    break;
                
                default:
                    // shouldn't be possible - parser will throw an error first
                    command->errMsg = strdup("unrecognized type");
                    command->type = CMD_ERROR;
            }

            if (command->type == CMD_ERROR) {
                // free things as required...
                return NULL;
            }
        }
    
        rows[i].values = values;
    }
    return rows;
}

// schemaToCmdMap
// schema: [ "id", "username", "isAdmin" ]
// cmd: [ "asAdmin" ]
// expected output: [ -1, -1, 0 ]
int* createSchemaToCmdMap(Table* table, Command* command) {
    I_Col_DA* i_Col_DA = command->as.insert->colDA; // shorthand

    // initialize to -1 for testing whether a value exists or not
    int* colMap = calloc(table->schema.colCount, sizeof(int));
    for (int i = 0; i < table->schema.colCount; i++) {
        colMap[i] = -1;
    }

    for (int i = 0; i < table->schema.colCount; i++) {
        for (int j = 0; j < i_Col_DA->count; j++) {
            if (!strcmp(table->schema.colDefs[i].name, i_Col_DA->cols[j]) == 0) continue;
            colMap[i] = j;
        }
    }
    return colMap;
}

bool validateInsert(Table* table, Command* command) {

    // validate table exists in DB
    if (!table) {
        command->errMsg = strdup("table not found");
        command->type = CMD_ERROR;
        return false;
    }

    I_Col_DA* i_Col_DA = command->as.insert->colDA; // shorthand

    // validate all columns in command present in table schema
    for (int i = 0; i < i_Col_DA->count; i++) {
        bool found = false;

        for (int j = 0; j < table->schema.colCount; j++) {
            if (strcmp(i_Col_DA->cols[i], table->schema.colDefs[j].name) == 0) found = true;
        }

        if (!found) {
            command->errMsg = strdup("unrecognized column entered");
            command->type = CMD_ERROR;
            return false;
        }
    }

    // validate no duplicate column names
    for (int i = 0; i < i_Col_DA->count; i++) {
        bool found = false;

        for (int j = i + 1; j < i_Col_DA->count; j++) {
            if (strcmp(i_Col_DA->cols[i], i_Col_DA->cols[j]) == 0) found = true;
        }

        if (found) {
            command->errMsg = strdup("duplicate column entered");
            command->type = CMD_ERROR;
            return false;
        }
    }

    return true;

}

Table* findTable(TableDA* tableDA, Command* command) {
    Table* table = NULL;

    for (int i = 0; i < tableDA->count; i++) {
        if (strcmp(tableDA->tables[i]->name, command->tableName) == 0) {
            table = tableDA->tables[i];
            break;
        }
    }
    return table;
}

bool insertRecord(TableDA* tableDA, Command* command) {

    Table* table = findTable(tableDA, command);

    if (!validateInsert(table, command)) return false;

    int* colMap = createSchemaToCmdMap(table, command);

    Row* rows = rowStructsFromInsertCmd(table, command, colMap);
    if (!rows) return false;

    insertRowsIntoPages(table, command, rows);

    return true;
}

/*
    SELECT WHERE
*/

bool validateSelect(Table* table, Command* command) {
    // validate all columns in command exist in table schema

    // validate no column duplicates

    return true;
}

S_Col_DA* getSelColsFromSchema(Table* table) {
    S_Col_DA* colDA = initS_Col_DA(4);
    for (int i = 0; i < table->schema.colCount; i++) {
        pushS_Col_DA(colDA, table->schema.colDefs[i].name);
    }
    return colDA;
}

// cmdToSchemaMap
// cmd: [ "username" ]
// schema: [ "id", "username", "isAdmin" ]
// expected output: [ 1 ]
int* createCmdToSchemaMap(Table* table, Command* command) {
    S_Col_DA* s_Col_DA = command->as.select->colDA; // shorthand

    // initialize to -1 for testing whether a value exists or not
    int* colMap = calloc(s_Col_DA->count, sizeof(int));
    for (int i = 0; i < s_Col_DA->count; i++) {
        colMap[i] = -1;
    }

    for (int i = 0; i < s_Col_DA->count; i++) {
        for (int j = 0; j < table->schema.colCount; j++) {
            if (!strcmp(s_Col_DA->cols[i], table->schema.colDefs[j].name) == 0) continue;
            colMap[i] = j;
        }
    }
    return colMap;
}

int findWhereCol(Table* table, Command* command) {
    for (int i = 0; i < table->schema.colCount; i++) {

        if (!strcmp(table->schema.colDefs[i].name, command->as.select->w_clause->colName) == 0) continue;
        return i;
    }
    return -1;
}

bool keepBasedOnWhereClause(Command* command, ColType whereType, Value* rowValue, Value* whereValue, Operator whereOperator) {
    bool isKeep = false;
    switch (whereOperator) {
        case OP_EQ:
            switch (whereType) {
                case TYPE_INT:
                    if (rowValue->as.intV == whereValue->as.intV) isKeep = true;
                    break;
                case TYPE_BOOL:
                    if (rowValue->as.boolV == whereValue->as.boolV) isKeep = true;
                    break;
                case TYPE_VARCHAR:
                    if (strcmp(rowValue->as.strV, whereValue->as.strV) == 0) isKeep = true;
                    break;
            }
    }
    return isKeep;
}

Value* convertStringToValue(Command* command, ColType type, char* rawValue) {
    Value* value = calloc(1, sizeof(Value));
    switch (type) {
        case TYPE_INT:
            char* endptr;
            int val = (int) strtol(rawValue, &endptr, 10);
            if (*endptr != '\0') {
                command->errMsg = strdup("int column has non-int value");
                command->type = CMD_ERROR;
            } else {
                value->as.intV = val;
            }
            break;

        case TYPE_BOOL:
            if (strcmp(rawValue, "true") == 0) {
                value->as.boolV = true;
            } else if (strcmp(rawValue, "false") == 0) {
                value->as.boolV = false;
            } else {
                command->errMsg = strdup("bool column has non-bool value");
                command->type = CMD_ERROR;
            }
            break;

        case TYPE_VARCHAR:
            if (strlen(rawValue) >= VARCHAR) {
                command->errMsg = strdup("string is too long");
                command->type = CMD_ERROR;
            } else {
                value->as.strV = strdup(rawValue);
            }
            break;
        
        default:
            // shouldn't be possible - parser will throw an error first
            command->errMsg = strdup("unrecognized type");
            command->type = CMD_ERROR;
    }
    return value;
}

Row* filterBasedOnColumns(Table* table, Command* command, Row* row, int* colMap) {
    Row* filteredRow = calloc(1, sizeof(Row));
    filteredRow->isDeleted = row->isDeleted;
    filteredRow->values = calloc(command->as.select->colDA->count, sizeof(Value));

    for (int i = 0; i < command->as.select->colDA->count; i++) {

        switch (table->schema.colDefs[colMap[i]].type) {
            case TYPE_INT:
                filteredRow->values[i].as.intV = row->values[colMap[i]].as.intV;
                break;
            case TYPE_BOOL:
                filteredRow->values[i].as.boolV = row->values[colMap[i]].as.boolV;
                break;
            case TYPE_VARCHAR:
                filteredRow->values[i].as.strV = strdup(row->values[colMap[i]].as.strV);
                break;
        }
    }
    return filteredRow;
}

/*
    get row with all columns
    if WHERE: decide whether to keep row
    create a new row consisting of only columns listed in command

    plenty of optimisation possible here, wanted to keep it simple
        - combine get, filter and WHERE in one operation? (only malloc what needs to be allocated)
        - deserialize all rows in a single operation rather than 1-by-one?
            - this means a single large malloc, rather than many small ones
*/
RowDA* getRowsFromDB(Table* table, Command* command, int* colMap) {

    W_Clause* w_clause = command->as.select->w_clause; // shorthand

    RowDA* rowsDA = initRow_DA(4);

    bool hasWhere = (w_clause != NULL);
    int whereIndex = -1;
    ColType whereType;
    Operator whereOperator;
    Value* whereValue = NULL;

    if (hasWhere) {
        whereIndex = findWhereCol(table, command);
        whereType = table->schema.colDefs[whereIndex].type;
        whereOperator = w_clause->operator;
        whereValue = convertStringToValue(command, whereType, w_clause->value);
    }
    for (int i = 0; i < table->rowCount; i++) {

        Row* row = deserializeRowFromPage(table, i);

        if (hasWhere) {
            if (!keepBasedOnWhereClause(command, whereType, &row->values[whereIndex], whereValue, whereOperator)) {
                // freeRow
                continue;
            };
        }

        Row* filteredRow = filterBasedOnColumns(table, command, row, colMap);

        // freeRow

        pushRow_DA(rowsDA, filteredRow);
    }
    return rowsDA;
}

RowDA* selectRecords(TableDA* tableDA, Command* command) {
    Table* table = findTable(tableDA, command);

    if (!table) {
        command->errMsg = strdup("table not found");
        command->type = CMD_ERROR;
        return NULL;
    }

    // populate colDA with all cols * was used
    if (command->as.select->isSelAll) {
        command->as.select->colDA = getSelColsFromSchema(table);
    }

    if (!validateSelect(table, command)) return false;

    int* colMap = createCmdToSchemaMap(table, command);

    RowDA* rows = getRowsFromDB(table, command, colMap);

    return rows;
}

TableDA* dropTable(TableDA* tableDA, Command* command) {
    Table* table = findTable(tableDA, command);

    if (!table) {
        command->errMsg = strdup("table not found");
        command->type = CMD_ERROR;
        return NULL;
    }

    int result = deleteTableData(table->name);
    command->type = CMD_ERROR;
    switch (result) {
        case 0:
            command->type = CMD_DROP;
            break;
        case -1:
            command->errMsg = strdup("failed to delete table metadata");
            break;
        case -2:
            command->errMsg = strdup("failed to delete table data");
            break;
        case -3:
            command->errMsg = strdup("failed to delete table directory");
            break;
    }

    if (command->type == CMD_ERROR) return tableDA;

    TableDA* newTableDA = initTable_DA(4);

    for (int i = 0; i < tableDA->count; i++) {
        if (strcmp(tableDA->tables[i]->name, command->tableName) == 0) {
            continue;
        }
        pushTable_DA(newTableDA, tableDA->tables[i]);
    }

    // need to delete table metadata from file
    return newTableDA;
}
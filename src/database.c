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
        push_PageDA(table->pageDA, page);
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
/*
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
*/

// get all rows from DB
// used if there is a WHERE clause to deal with
Row* deserializeRowFromPage(Table* table, int rowIndex) {
    ColDA* schemaColDA = table->schema.colDA;

    Row* row = calloc(1, sizeof(Row));
    row->valueDA = init_ValueDA(table->schema.colDA->count);
    
    Page* page = lazyLoadPage(table, rowIndex);

    int rowOffset = rowIndex % table->schema.rowsPerPage;
    size_t offset = rowOffset * table->schema.rowSize;

    memcpy(&row->isDeleted, &page->data[offset], sizeof(bool));
    offset += sizeof(bool);

    for (int i = 0; i < schemaColDA->count; i++) {
        
        Value* value = calloc(1, sizeof(Value));
        Col* col = schemaColDA->cols[i];

        switch (col->type) {
            case TYPE_INT:
                memcpy(&value->as.intV, &page->data[offset], col->length);
                offset += col->length;
                break;
            case TYPE_BOOL:
                memcpy(&value->as.boolV, &page->data[offset], col->length);
                offset += col->length;
                break;
            case TYPE_VARCHAR:
                value->as.strV = calloc(1, col->length);
                memcpy(value->as.strV, &page->data[offset], col->length);
                offset += col->length;
                break;
        }


        push_ValueDA(row->valueDA, value);
    }
    return row;
}

void serializeRowToPage(Table* table, Page* page, Row* row) {

    int rowOffset = table->rowCount % table->schema.rowsPerPage;

    size_t offset = rowOffset * table->schema.rowSize;

    memcpy(&page->data[offset], &row->isDeleted, sizeof(bool));
    offset += sizeof(bool);

    for (int i = 0; i < table->schema.colDA->count; i++) {

        Value* value = row->valueDA->values[i];
        Col* col = table->schema.colDA->cols[i];

        switch (col->type) {
            case TYPE_INT:
                memcpy(&page->data[offset], &value->as.intV, col->length);
                offset += col->length;
                break;
            case TYPE_BOOL:
                memcpy(&page->data[offset], &value->as.boolV, col->length);
                offset += col->length;
                break;
            case TYPE_VARCHAR:
                memcpy(&page->data[offset], value->as.strV, col->length);
                offset += col->length;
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
// since updating 
size_t calcRowValuesSize(TableSchema* schema) {
    size_t rowValuesSize = 0;
    for (int i = 0; i < schema->colDA->count; i++) {
        rowValuesSize += schema->colDA->cols[i]->length;
    }
    return rowValuesSize;
}

void deepCopyCols(Table* table, Command* command) {
    ColDA* cmdColDA = command->as.create->colDA; // shorthand

    ColDA* schemaColDA = table->schema.colDA; // shorthand

    // ColDA* schemaColDA = init_ColDA(cmdColDA->count);

    for (int i = 0; i < cmdColDA->count; i++) {
        Col* cmdCol = cmdColDA->cols[i];
        Col* schemaCol = calloc(1, sizeof(Col));

        if (strlen(cmdCol->name) > MAX_COL_NAME) {
            command->errMsg = strdup("column name is too long");
            command->type = CMD_ERROR;
            return;
        }

        schemaCol->name = strdup(cmdCol->name);
        schemaCol->length = cmdCol->length;
        schemaCol->type = cmdCol->type;
        for (int j = 0; j < 8; j++) {
            schemaCol->attr[j] = cmdCol->attr[j];
        }
        push_ColDA(schemaColDA, schemaCol);
    }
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
        return false;
    }

    // Validation: Column attributes
    for (int i = 0; i < command->as.create->colDA->count; i++) {
        Col* col = command->as.create->colDA->cols[i];
        if (col->attr[COL_AUTO_INCREMENT] == true && col->type != TYPE_INT) {
            command->errMsg = strdup("invalid data type for auto_increment");
            command->type = CMD_ERROR;
            return false;
        }
    }

    return true;
}

Table* createTable(TableDA* tableDA, Command* command) {

    if (!validateCreate(tableDA, command)) return NULL;

    Table* table = make_Table(command->tableName, 4, 1);

    deepCopyCols(table, command);
    if (!table->schema.colDA->count) {
        // free_Table()
        return NULL;
    }

    size_t rowSize = calcRowValuesSize(&table->schema) + calcRowMetadataSize();

    table->schema.rowSize = rowSize;
    table->schema.rowsPerPage = PAGE_SIZE / rowSize;

    return table;
}

/*
    INSERT INTO
*/

void insertRowsIntoPages(Table* table, Command* command, RowDA* rowDA) {
    RowDA* cmdRowDA = command->as.insert->rowsDA; // shorthand

    // rows -> table->page[DATA]
    for (int i = 0; i < cmdRowDA->count; i++) {

        /* 
            Rather than duplicating the rows -> correct types, in typedRowsFromInsertCmd,
            could convert the values to the correct type here..
        */

        // load page from disk into memory or create a blank page 
        Page* currentPage = lazyLoadPage(table, table->rowCount);

        serializeRowToPage(table, currentPage, rowDA->rows[i]);
        table->rowCount++;
    }

    for (int i = 0; i < table->pageDA->count; i++) {
        savePage(table->pageDA->pages[i], table->name, i);
    }
}

/*
    Convert the string values from INSERT command into their correct types
*/
RowDA* typedRowsFromInsertCmd(Table* table, Command* command, int* colMap) {
    ColDA* schemaColDA = table->schema.colDA;
    RowDA* cmdRowDA = command->as.insert->rowsDA; // shorthand

    RowDA* validatedRowDA = init_RowDA(cmdRowDA->count);

    // iterate through insert rows
    for (int i = 0; i < cmdRowDA->count; i++) {

        Row* row = calloc(1, sizeof(Row));
        row->isDeleted = false;
        row->valueDA = init_ValueDA(schemaColDA->count);

        // iterate through schema cols
        for (int j = 0; j < schemaColDA->count; j++) {

            int mappedIndex = colMap[j];

            // if column omitted, and not AUTO_INCREMENT, throw an error. No nulls allowed in this DB
            if (mappedIndex == -1 && schemaColDA->cols[j]->attr[COL_AUTO_INCREMENT] == false) {
                command->errMsg = strdup("necessary column from table has been omitted");
                command->type = CMD_ERROR;
                return NULL;
            }

            // if column omitted, and AUTO_INCREMENT, get value from DB and push it
            if (mappedIndex == -1 && schemaColDA->cols[j]->attr[COL_AUTO_INCREMENT] == true) {
                Value* value = calloc(1, sizeof(Value));
                value->as.intV = table->autoIncValue;
                table->autoIncValue++;
                push_ValueDA(row->valueDA, value);
                continue;
            }

            char* rawValue = cmdRowDA->rows[i]->valueDA->values[mappedIndex]->as.strV;
 
            if (!rawValue) {
                command->errMsg = strdup("no value for a particular column");
                command->type = CMD_ERROR;
                return NULL;
            }

            Value* value = calloc(1, sizeof(Value));
            
            // coerce value from string into correct type
            switch (schemaColDA->cols[j]->type) {
                case TYPE_INT:
                    char* endptr;
                    int val = (int) strtol(rawValue, &endptr, 10);
                    if (*endptr != '\0') {
                        command->errMsg = strdup("int column has non-int value");
                        command->type = CMD_ERROR;
                    } else {
                        value->type = TYPE_INT;
                        value->as.intV = val;
                        // a value has been given for an AUTO_INCREMENT column
                        if (schemaColDA->cols[j]->attr[COL_AUTO_INCREMENT] == true) {
                            if (val < table->autoIncValue) {
                                command->errMsg = strdup("value for auto_inc column is lower than current value");
                                command->type = CMD_ERROR;
                            } else {
                                table->autoIncValue = ++val;
                            }
                        }
                    }
                    break;

                case TYPE_BOOL:
                    if (strcmp(rawValue, "true") == 0) {
                        value->as.boolV = true;
                        value->type = TYPE_BOOL;
                    } else if (strcmp(rawValue, "false") == 0) {
                        value->as.boolV = false;
                        value->type = TYPE_BOOL;
                    } else {
                        command->errMsg = strdup("bool column has non-bool value");
                        command->type = CMD_ERROR;
                    }
                    break;

                case TYPE_VARCHAR:
                    if (strlen(rawValue) >= schemaColDA->cols[j]->length) {
                        command->errMsg = strdup("string is too long");
                        command->type = CMD_ERROR;
                    } else {
                        // strdup will choose the 'correct' length - not the length of VARCHAR, leading to garbage values in Page
                        // value->as.strV = strdup(rawValue);
                        value->type = TYPE_VARCHAR;
                        value->as.strV = calloc(1, schemaColDA->cols[j]->length);
                        strncpy(value->as.strV, rawValue, schemaColDA->cols[j]->length - 1);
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
            push_ValueDA(row->valueDA, value);
        }
    
        push_RowDA(validatedRowDA, row);
    }
    return validatedRowDA;
}

// schemaToCmdMap
// schema: [ "id", "username", "isAdmin" ]
// cmd: [ "asAdmin" ]
// expected output: [ -1, -1, 0 ]
int* createSchemaToCmdMap(Table* table, Command* command) {
    ColDA* cmdColDA = command->as.insert->colDA; // shorthand

    // initialize to -1 for testing whether a value exists or not
    ColDA* schemaColDA = table->schema.colDA;
    
    int* colMap = calloc(schemaColDA->count, sizeof(int));
    for (int i = 0; i < schemaColDA->count; i++) {
        colMap[i] = -1;
    }

    for (int i = 0; i < schemaColDA->count; i++) {
        for (int j = 0; j < cmdColDA->count; j++) {
            if (!strcmp(schemaColDA->cols[i]->name, cmdColDA->cols[j]->name) == 0) continue;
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

    ColDA* cmdColDA = command->as.insert->colDA; // shorthand
    ColDA* schemaColDA = table->schema.colDA;

    // validate all columns in command present in table schema
    for (int i = 0; i < cmdColDA->count; i++) {
        bool found = false;

        for (int j = 0; j < schemaColDA->count; j++) {
            if (strcmp(cmdColDA->cols[i]->name, schemaColDA->cols[j]->name) == 0) found = true;
        }

        if (!found) {
            command->errMsg = strdup("unrecognized column entered");
            command->type = CMD_ERROR;
            return false;
        }
    }

    // validate no duplicate column names
    for (int i = 0; i < cmdColDA->count; i++) {
        bool found = false;

        for (int j = i + 1; j < cmdColDA->count; j++) {
            if (strcmp(cmdColDA->cols[i]->name, cmdColDA->cols[j]->name) == 0) found = true;
        }

        if (found) {
            command->errMsg = strdup("duplicate column entered");
            command->type = CMD_ERROR;
            return false;
        }
    }

    return true;

}

bool insertRecord(TableDA* tableDA, Command* command) {

    Table* table = findTable(tableDA, command->tableName);

    if (!validateInsert(table, command)) return false;

    int* colMap = createSchemaToCmdMap(table, command);

    RowDA* validatedRowDA = typedRowsFromInsertCmd(table, command, colMap);
    free(colMap);

    if (!validatedRowDA) return false;

    insertRowsIntoPages(table, command, validatedRowDA);

    free_RowDA(validatedRowDA);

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

// for when select * is used
ColDA* copyColDAFromSchema(Table* table) {
    ColDA* schemaColDA = table->schema.colDA;
    ColDA* colDA = init_ColDA(schemaColDA->count);
    for (int i = 0; i < schemaColDA->count; i++) {
        Col* col = calloc(1, sizeof(Col));
        col->name = strdup(schemaColDA->cols[i]->name);
        push_ColDA(colDA, col);
    }
    return colDA;
}

// cmdToSchemaMap
// cmd: [ "username" ]
// schema: [ "id", "username", "isAdmin" ]
// expected output: [ 1 ]
int* createCmdToSchemaMap(Table* table, Command* command) {
    ColDA* cmdColDA = command->as.select->colDA; // shorthand
    ColDA* schemaColDA = table->schema.colDA;

    // initialize to -1 for testing whether a value exists or not
    int* colMap = calloc(cmdColDA->count, sizeof(int));
    for (int i = 0; i < cmdColDA->count; i++) {
        colMap[i] = -1;
    }

    for (int i = 0; i < cmdColDA->count; i++) {
        for (int j = 0; j < schemaColDA->count; j++) {
            if (!strcmp(cmdColDA->cols[i]->name, schemaColDA->cols[j]->name) == 0) continue;
            // append type to cmdColDA (for printing JSON)
            cmdColDA->cols[i]->type = schemaColDA->cols[j]->type;
            colMap[i] = j;
        }
    }
    return colMap;
}

int findWhereCol(Table* table, Command* command) {
    ColDA* cmdColDA = command->as.select->colDA; // shorthand
    ColDA* schemaColDA = command->as.select->colDA;
    for (int i = 0; i < schemaColDA->count; i++) {

        if (!strcmp(schemaColDA->cols[i]->name, command->as.select->w_clause->colName) == 0) continue;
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

Value* convertStringToValue(Command* command, ColType type, int length, char* rawValue) {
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
            if (strlen(rawValue) >= length) {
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
    ColDA* cmdColDA = command->as.select->colDA;
    ColDA* schemaColDA = table->schema.colDA;

    Row* filteredRow = calloc(1, sizeof(Row));
    filteredRow->isDeleted = row->isDeleted;
    filteredRow->valueDA = init_ValueDA(cmdColDA->count);

    // cols in cmd <= cols in schema, leading to the filter of columns (if requested)
    for (int i = 0; i < cmdColDA->count; i++) {

        Value* value = calloc(1, sizeof(Value));

        int mappedIndex = colMap[i];
        Value* rowValue = row->valueDA->values[mappedIndex];

        switch (schemaColDA->cols[mappedIndex]->type) {
            case TYPE_INT:
                value->as.intV = rowValue->as.intV;
                break;
            case TYPE_BOOL:
                value->as.boolV = rowValue->as.boolV;
                break;
            case TYPE_VARCHAR:
                value->as.strV = strdup(rowValue->as.strV);
                break;
        }
        push_ValueDA(filteredRow->valueDA, value);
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

    RowDA* rowsDA = init_RowDA(4);

    bool hasWhere = (w_clause != NULL);
    int whereIndex = -1;
    ColType whereType;
    Operator whereOperator;
    Value* whereValue = NULL;
    int whereLength;

    if (hasWhere) {
        whereIndex = findWhereCol(table, command);
        whereType = table->schema.colDA->cols[whereIndex]->type;
        whereLength = table->schema.colDA->cols[whereIndex]->length;
        whereOperator = w_clause->operator;
        whereValue = convertStringToValue(command, whereType, whereLength, w_clause->value);
    }
    for (int i = 0; i < table->rowCount; i++) {

        Row* row = deserializeRowFromPage(table, i);

        if (hasWhere) {
            if (!keepBasedOnWhereClause(command, whereType, row->valueDA->values[whereIndex], whereValue, whereOperator)) {
                // freeRow
                continue;
            };
        }

        Row* filteredRow = filterBasedOnColumns(table, command, row, colMap);

        // freeRow

        push_RowDA(rowsDA, filteredRow);
    }
    return rowsDA;
}

SelectResponse* selectRecords(TableDA* tableDA, Command* command) {
    Table* table = findTable(tableDA, command->tableName);

    if (!table) {
        command->errMsg = strdup("table not found");
        command->type = CMD_ERROR;
        return NULL;
    }

    // populate colDA with all cols * was used
    if (command->as.select->isSelAll) {
        command->as.select->colDA = copyColDAFromSchema(table);
    }

    if (!validateSelect(table, command)) return NULL;

    int* colMap = createCmdToSchemaMap(table, command);

    RowDA* rowsFromDB = getRowsFromDB(table, command, colMap);
    
    free(colMap);

    SelectResponse* selectResponse = calloc(1, sizeof(SelectResponse));
    selectResponse->colDA = command->as.select->colDA;
    selectResponse->rowDA = rowsFromDB;

    return selectResponse;
}

bool dropTable(TableDA* tableDA, Command* command) {
    Table* table = findTable(tableDA, command->tableName);

    if (!table) {
        command->errMsg = strdup("table not found");
        command->type = CMD_ERROR;
        return NULL;
    }

    int result = deleteTableFiles(table->name);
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

    if (command->type == CMD_ERROR) return false;

    for (int i = 0; i < tableDA->count; ) {
        if (strcmp(tableDA->tables[i]->name, command->tableName) == 0) {
            for (int j = i; j < tableDA->count - 1; j++) {
                tableDA->tables[j] = tableDA->tables[j + 1];
            }
            tableDA->count--;
        } else {
            i++;
        }
    }
    deleteTableFiles(table->name);
    free_Table(table);

    return true;
}
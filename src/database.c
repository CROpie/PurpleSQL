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

        value->type = col->type;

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

    for (int i = 0; i < cmdColDA->count; i++) {
        Col* cmdCol = cmdColDA->cols[i];
        Col* schemaCol = calloc(1, sizeof(Col));

        if (strlen(cmdCol->name) > MAX_COL_NAME) {
            command->errMsg = strdup("column name is too long");
            command->type = CMD_ERROR;
            return;
        }

        schemaCol->name = strdup(cmdCol->name);
        if (cmdCol->tableName) {
            schemaCol->tableName = strdup(cmdCol->tableName);
        } else {
            schemaCol->tableName = NULL;
        }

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

    // was inefficiently saving all pages every single insert
    // need to start from the current changed one
    int rowIndex = table->rowCount;
    int firstNewPage = rowIndex / table->schema.rowsPerPage;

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

    for (int i = firstNewPage; i < table->pageDA->count; i++) {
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
    SELECT JOIN WHERE
*/

// update to include table name too
int findColumnIndexFromSchema(ColDA* schemaColDA, Col* col, bool compareTable) {

    for (int i = 0; i < schemaColDA->count; i++) {

        if (!strcmp(schemaColDA->cols[i]->name, col->name) == 0) continue;

        /*
            compareTable is false when testing JOIN columns against the original table schema
            col->tableName is false when a table name was not supplied in the command (in the form of table1.col)
            It is not necessary to include a tableName unless joining columns in different tables that have the same name
        */
        if (compareTable && col->tableName) {
            if (!strcmp(schemaColDA->cols[i]->tableName, col->tableName) == 0) continue;
        }
        return i;
    }
    return -1;
}

bool keepBasedOnWhereClause(ColType whereType, Value* rowValue, Value* whereValue, Operator whereOperator) {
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

Value* convertStringToTypedValue(Command* command, ColType type, int length, char* rawValue) {
    Value* value = calloc(1, sizeof(Value));
    switch (type) {
        case TYPE_INT:
            char* endptr;
            int val = (int) strtol(rawValue, &endptr, 10);
            if (*endptr != '\0') {
                command->errMsg = strdup("int column has non-int value");
                command->type = CMD_ERROR;
                return NULL;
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
                return NULL;
            }
            break;

        case TYPE_VARCHAR:
            if (strlen(rawValue) >= length) {
                command->errMsg = strdup("string is too long");
                command->type = CMD_ERROR;
                return NULL;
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

Row* filterBasedOnColumns(Row* row, ColDA* selectedColDA) {

    Row* filteredRow = calloc(1, sizeof(Row));

    filteredRow->isDeleted = row->isDeleted;
    filteredRow->valueDA = init_ValueDA(selectedColDA->count);

    for (int i = 0; i < selectedColDA->count; i++) {
        Col* col = selectedColDA->cols[i];

        Value* value = calloc(1, sizeof(Value));

        Value* rowValue = row->valueDA->values[col->schemaIndex];

        switch (col->type) {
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

RowDA* getAllRowsFromDatabase(Table* table) {
    RowDA* rowDA = init_RowDA(table->rowCount);
    for (int i = 0; i < table->rowCount; i++) {
        push_RowDA(rowDA, deserializeRowFromPage(table, i));
    }
    return rowDA;
}

Row* deepCopyRow(Row* row) {
    Row* copiedRow = calloc(1, sizeof(Row));
    copiedRow->isDeleted = row->isDeleted;

    copiedRow->valueDA = init_ValueDA(row->valueDA->count);

    for (int i = 0; i < row->valueDA->count; i++) {
        Value* value = row->valueDA->values[i];
        Value* copy = calloc(1, sizeof(Value));
        copy->type = value->type;
        switch (value->type) {
            case TYPE_INT:
                copy->as.intV = value->as.intV;
                break;
            case TYPE_VARCHAR:
                copy->as.strV = strdup(value->as.strV);
                break;
            case TYPE_BOOL:
                copy->as.boolV = value->as.boolV;
                break;
        }
        push_ValueDA(copiedRow->valueDA, copy);
    }
    return copiedRow;
}

Row* createMergedRow(Row* rowOne, Row* rowTwo, int mergedColCount) {
    Row* mergedRow = calloc(1, sizeof(Row));
    mergedRow->isDeleted = false;

    mergedRow->valueDA = init_ValueDA(mergedColCount);

    for (int i = 0; i < rowOne->valueDA->count; i++) {
        Value* value = rowOne->valueDA->values[i];
        Value* copy = calloc(1, sizeof(Value));
        copy->type = value->type;
        switch (value->type) {
            case TYPE_INT:
                copy->as.intV = value->as.intV;
                break;
            case TYPE_VARCHAR:
                copy->as.strV = strdup(value->as.strV);
                break;
            case TYPE_BOOL:
                copy->as.boolV = value->as.boolV;
                break;
        }
        push_ValueDA(mergedRow->valueDA, copy);
    }

    for (int i = 0; i < rowTwo->valueDA->count; i++) {
        Value* value = rowTwo->valueDA->values[i];
        Value* copy = calloc(1, sizeof(Value));
        copy->type = value->type;
        switch (value->type) {
            case TYPE_INT:
                copy->as.intV = value->as.intV;
                break;
            case TYPE_VARCHAR:
                copy->as.strV = strdup(value->as.strV);
                break;
            case TYPE_BOOL:
                copy->as.boolV = value->as.boolV;
                break;
        }
        push_ValueDA(mergedRow->valueDA, copy);
    }
    return mergedRow;
}

RowDA* filterValuesBasedOnColSel(RowDA* rowDA, ColDA* selectedColDA) {

    RowDA* colFilteredRowDA = init_RowDA(rowDA->count);
    for (int i = 0; i < rowDA->count; i++) {
        Row* row = filterBasedOnColumns(rowDA->rows[i], selectedColDA);
        push_RowDA(colFilteredRowDA, row);
    }
    free_RowDA(rowDA);
    return colFilteredRowDA;
}

// update column to include type, length
// also with index (from allCols array), which will allow it to work even with JOIN
void populateJoinOrWhereColumn(Col* col, ColDA* mergedColDA) {

    col->schemaIndex = findColumnIndexFromSchema(mergedColDA, col, true);

    Col* matchingColInSchema = mergedColDA->cols[col->schemaIndex];
    col->type = matchingColInSchema->type;
    col->length = matchingColInSchema->length;
}

RowDA* mergeRows(Table* tableOne, Table* tableTwo, J_Clause* j_clause, ColDA* mergedColDA) {

    RowDA* tableOneRowDA = getAllRowsFromDatabase(tableOne);
    RowDA* tableTwoRowDA = getAllRowsFromDatabase(tableTwo);

    populateJoinOrWhereColumn(j_clause->colA, mergedColDA);
    populateJoinOrWhereColumn(j_clause->colB, mergedColDA);

    /*
        In order to form a combined row, need to determine the column index of j_clause cols in their _original_ schema
        Original schema doesn't include tableName so instructing this function to not check for tablename
    */

    int colAIndexInTable1 = findColumnIndexFromSchema(tableOne->schema.colDA, j_clause->colA, false);
    int colBIndexInTable2 = findColumnIndexFromSchema(tableTwo->schema.colDA, j_clause->colB, false);

    RowDA* mergedRowDA = init_RowDA(tableOneRowDA->count);

    /*
        Iterate through all rows in table 1
            Find the value of j_clause column(A)
            Iterate through all rows in table 2
                Find the value of j_clause column(B)
                Compare A with B
                If match: create a row
    */
    for (int i = 0; i < tableOneRowDA->count; i++) {
        Value* valueA = tableOneRowDA->rows[i]->valueDA->values[colAIndexInTable1];
        for (int j = 0; j < tableTwoRowDA->count; j++) {
            bool isFound = false;
            
            Value* valueB = tableTwoRowDA->rows[j]->valueDA->values[colBIndexInTable2];

            // assume operator is = for now
            switch (j_clause->colA->type) {

                case TYPE_INT:
                    if (valueA->as.intV == valueB->as.intV) {
                        isFound = true;
                    }
                    break;
            }

            if (isFound) {
                Row* mergedRow = createMergedRow(tableOneRowDA->rows[i], tableTwoRowDA->rows[j], mergedColDA->count);
                push_RowDA(mergedRowDA, mergedRow);
                // skip to next iteration of i
                j = tableTwoRowDA->count;
            }
        }
    }
    return mergedRowDA;
}

ColDA* createMergedSchema(Table* tableOne, Table* tableTwo) {

    ColDA* tableOneColDA = tableOne->schema.colDA;
    ColDA* tableTwoColDA = tableTwo->schema.colDA;

    ColDA* mergedDA = init_ColDA(tableOneColDA->count + tableTwoColDA->count);

    int index = 0;

    for (int i = 0; i < tableOneColDA->count; i++) {
        Col* schemaCol = tableOne->schema.colDA->cols[i];
        Col* col = calloc(1, sizeof(Col));
        col->tableName = strdup(tableOne->name);
        col->name = strdup(schemaCol->name);
        col->length = schemaCol->length;
        col->type = schemaCol->type;
        col->schemaIndex = index;
        index++;
        push_ColDA(mergedDA, col);
    }

    for (int i = 0; i < tableTwoColDA->count; i++) {
        Col* schemaCol = tableTwo->schema.colDA->cols[i];
        Col* col = calloc(1, sizeof(Col));
        col->tableName = strdup(tableTwo->name);
        col->name = strdup(schemaCol->name);
        col->length = schemaCol->length;
        col->type = schemaCol->type;
        col->schemaIndex = index;
        index++;
        push_ColDA(mergedDA, col);
    }

    return mergedDA;
}

// Create a subset of columns based on the selection present in command
// it will have: name, tableName, length, type, schemaIndex (which corresponds to position in row for given value)
ColDA* filterColsBasedOnSel(ColDA* allColDA, Command* command) {
    ColDA* filteredColDA = init_ColDA(command->as.select->colDA->count);

    for (int i = 0; i < allColDA->count; i++) {
        Col* schemaCol = allColDA->cols[i];

        for (int j = 0; j < command->as.select->colDA->count; j++) {
            Col* cmdCol = command->as.select->colDA->cols[j];

            // first check name, and if name matches, check table if present in command
            if (strcmp(schemaCol->name, cmdCol->name) != 0) continue;

            if (!cmdCol->tableName) {
                push_ColDA(filteredColDA, schemaCol);
                continue;
            }

            if (strcmp(schemaCol->tableName, cmdCol->tableName) == 0) {
                push_ColDA(filteredColDA, schemaCol);
            }
        }
    }
    return filteredColDA;
}

RowDA* filterRowsBasedOnWhere(Command* command, W_Clause* w_clause, RowDA* allRows) {

    Col* w_col = w_clause->col; // shorthand

    Value* typedWhereValue = convertStringToTypedValue(command, w_col->type, w_col->length, w_clause->value);

    if (!typedWhereValue) return NULL;

    RowDA* whereFilteredRowDA = init_RowDA(allRows->count);
    for (int i = 0; i < allRows->count; i++) {
        Row* row = allRows->rows[i];

        if (keepBasedOnWhereClause(w_col->type, row->valueDA->values[w_col->schemaIndex], typedWhereValue, w_clause->operator)) {
            Row* copiedRow = deepCopyRow(row);
            push_RowDA(whereFilteredRowDA, copiedRow);
        }
    }
    free_RowDA(allRows);
    return whereFilteredRowDA;
}

ColDA* generateAllCols(Table* table) {
    ColDA* allColDA = init_ColDA(table->schema.colDA->count);

    for (int i = 0; i < table->schema.colDA->count; i++) {
        Col* schemaCol = table->schema.colDA->cols[i];
        Col* col = calloc(1, sizeof(Col));
        col->tableName = strdup(table->name);
        col->name = strdup(schemaCol->name);
        col->length = schemaCol->length;
        col->type = schemaCol->type;
        col->schemaIndex = i;
        push_ColDA(allColDA, col);
    }

    return allColDA;
}

bool validateJoin(ColDA* mergedColDA, Command* command, Table* tableOne, Table* tableTwo) {
    int indexColA = findColumnIndexFromSchema(mergedColDA, command->as.select->j_clause->colA, true);
    int indexColB = findColumnIndexFromSchema(mergedColDA, command->as.select->j_clause->colB, true);

    if (indexColA == -1 || indexColB == -1) {
        command->errMsg = strdup("column not found");
        command->type = CMD_ERROR;
        return false;
    }

    if (mergedColDA->cols[indexColA]->type != mergedColDA->cols[indexColB]->type) {
        command->errMsg = strdup("type mismatch between columns to join");
        command->type = CMD_ERROR;
        return false;
    }

    // column is in all three of: cmd, table1 schema, table2 schema, _and_ table name is not specified

    if (!command->as.select->isSelAll) {
        for (int i = 0; i < command->as.select->colDA->count; i++) {
            Col* cmdCol = command->as.select->colDA->cols[i];
            if (cmdCol->tableName) continue;

            for (int j = 0; j < tableOne->schema.colDA->count; j++) {
                Col* table1Col = tableOne->schema.colDA->cols[j];

                if (strcmp(cmdCol->name, table1Col->name) != 0) continue;

                for (int k = 0; k < tableTwo->schema.colDA->count; k++) {
                    Col* table2Col = tableTwo->schema.colDA->cols[k];

                    if (strcmp(cmdCol->name, table2Col->name) != 0) continue;

                    command->errMsg = strdup("selected column exists in multiple tables but table not specified");
                    command->type = CMD_ERROR;
                    return false;
                }
            }
        }
    }

    // column is in all three of: where_clause, table1 schema, table2 schema, _and_ table name is not specified in where clause
    if (command->as.select->w_clause) {

        Col* whereCol = command->as.select->w_clause->col;

        for (int i = 0; i < tableOne->schema.colDA->count; i++) {
            Col* table1Col = tableOne->schema.colDA->cols[i];

            if (strcmp(whereCol->name, table1Col->name) != 0) continue;

            for (int j = 0; j < tableTwo->schema.colDA->count; j++) {
                Col* table2Col = tableTwo->schema.colDA->cols[j];

                if (strcmp(whereCol->name, table2Col->name) != 0) continue;

                if (!whereCol->tableName) {
                    command->errMsg = strdup("where column exists in multiple tables but table not specified");
                    command->type = CMD_ERROR;
                    return false;
                }
            }
        }
        
    }

    return true;
}

bool validateSelect(TableDA* tableDA, Command* command) {

    // validate first table exists in database
    Table* table = findTable(tableDA, command->tableName);
    
    Table* joinTable;

    if (!table) {
        command->errMsg = strdup("table not found");
        command->type = CMD_ERROR;
        return false;
    }
    S_Cmd* s_cmd = command->as.select;

    ColDA* schemaColDA = table->schema.colDA;
    ColDA* cmdColDA = s_cmd->colDA;

    if (s_cmd->j_clause) {
        joinTable = findTable(tableDA, s_cmd->j_clause->tableName);

        if (!joinTable) {
            command->errMsg = strdup("table to join with not found");
            command->type = CMD_ERROR;
            return NULL;
        }

        schemaColDA = createMergedSchema(table, joinTable);

        if (!validateJoin(schemaColDA, command, table, joinTable)) return NULL;
    }

    if (!s_cmd->isSelAll) {

        // validate all columns in command exist in table schema
        for (int i = 0; i < cmdColDA->count; i++) {

            bool isFound = false;
            for (int j = 0; j < schemaColDA->count; j++) {

                // match found, if j_clause check table too
                if (strcmp(cmdColDA->cols[i]->name, schemaColDA->cols[j]->name) == 0) {

                    // same name but different table: not a match
                    if (command->as.select->j_clause) {

                        if (cmdColDA->cols[i]->tableName) {
                            if (strcmp(cmdColDA->cols[i]->tableName, schemaColDA->cols[j]->tableName) != 0) continue;
                        }
                    }

                    isFound = true;
                    
                }
            }

            if (!isFound) {
                command->errMsg = strdup("column not found");
                command->type = CMD_ERROR;
                return false;
            }
        }

        // validate no column duplicates
        for (int i = 0; i < cmdColDA->count; i++) {
            bool isDupe = false;
            for (int j = i + 1; j < cmdColDA->count; j++) {
                if (strcmp(cmdColDA->cols[i]->name, cmdColDA->cols[j]->name) == 0) isDupe = true;
            }

            if (isDupe) {
                command->errMsg = strdup("column requested more than once");
                command->type = CMD_ERROR;
                return false;
            }
        }
    }

    // (For JOIN, this will search the combined schema)
    if (s_cmd->w_clause) {



        bool isFound = false;

        for (int i = 0; i < schemaColDA->count; i++) {

            if (strcmp(schemaColDA->cols[i]->name, s_cmd->w_clause->col->name) == 0) {

                // if where column has a table specified, check that the found column comes from that table
                if (s_cmd->w_clause->col->tableName) {
                    if (strcmp(schemaColDA->cols[i]->tableName, s_cmd->w_clause->col->tableName) == 0) {
                        isFound = true;
                    }
                } else {
                    isFound = true;
                }
            }
        }
        if (!isFound) {
            command->errMsg = strdup("column specified in where clause not found");
            command->type = CMD_ERROR;
            return false;
        }
    }

    return true;
}

SelectResponse* selectRecords(TableDA* tableDA, Command* command) {


    /* Perform as much validation as possible before reading database */
    if (!validateSelect(tableDA, command)) return NULL;

    Table* table = findTable(tableDA, command->tableName);

    // These initially will contain every possible column and every possible row (including JOIN: merged cols and rows)
    // Based on command, they will get filtered down
    ColDA* allColDA;
    RowDA* allRowsDA;

    if (command->as.select->j_clause) {
        Table* tableTwo = findTable(tableDA, command->as.select->j_clause->tableName);
        allColDA = createMergedSchema(table, tableTwo);
        allRowsDA = mergeRows(table, tableTwo, command->as.select->j_clause, allColDA);
    } else {
        allColDA = generateAllCols(table);
        allRowsDA = getAllRowsFromDatabase(table);
    }

    if (command->as.select->w_clause) {
        populateJoinOrWhereColumn(command->as.select->w_clause->col, allColDA);
        allRowsDA = filterRowsBasedOnWhere(command, command->as.select->w_clause, allRowsDA);
    }

    // error in one of the above functions
    // command will already be populated with the error and message
    if (!allRowsDA) return NULL;

    if (!command->as.select->isSelAll) {
        // take the complete list of columns, and only keep those requested in command
        allColDA = filterColsBasedOnSel(allColDA, command);

        // only keep the values from the requested columns
        allRowsDA = filterValuesBasedOnColSel(allRowsDA, allColDA);
    }

    SelectResponse* selectResponse = calloc(1, sizeof(SelectResponse));
    selectResponse->colDA = allColDA;
    selectResponse->rowDA = allRowsDA;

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
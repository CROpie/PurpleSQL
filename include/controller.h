#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "dbstruct.h"
#include "tokenizer.h"
#include "parser.h"
#include "database.h"
#include "persister.h"
#include "repl.h"
#include "jsonencoder.h"

char* run(TableDA* tableDA, char* input, char* dbName);
double now_ms(void);
double now_s(void);

#endif
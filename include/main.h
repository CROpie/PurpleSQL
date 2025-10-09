#ifndef APPMAIN_H
#define APPMAIN_H

#include "dbstruct.h"
#include "tokenizer.h"
#include "parser.h"
#include "database.h"
#include "persister.h"
#include "repl.h"
#include "controller.h"

typedef struct {
  int client_fd;
  TableDA* tableDA;
} ClientArgs;

#endif

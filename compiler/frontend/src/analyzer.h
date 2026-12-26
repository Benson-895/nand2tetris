#ifndef ANALYZER_H
#define ANALYZER_H

#include <stdbool.h>

#include "analyzer.h"
#include "compilationEngine.h"

int check_if_jack_file(const char *jackFilePath);
bool process_file(const char *jackFilePath, Engine *e, SymTable *classTable, SymTable *methodTable);
bool process_dir(const char *jackFileDir, Engine *e, SymTable *classTable, SymTable *methodTable);

#endif

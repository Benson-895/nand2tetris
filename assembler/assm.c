#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef struct Table
{
    char *symbol;
    uint16_t binary;
} InstructionTable;

typedef struct Cisnt
{
    char jump[4];
    char dest[4];
    char comp[4];
} CInstruction;

typedef enum instruction
{
    INST_INVALID,
    INST_EMPTY,
    INST_LABEL,
    INST_A, 
    INST_C,
} InstructionType;

#define A_STRING_SIZE 64
#define LABEL_SIZE 64
typedef struct systemaddressTableEntry
{
    char label[LABEL_SIZE];
    uint16_t address;
} systemEntry;

typedef struct systemTable
{
    systemEntry *entry;
    size_t count;
    size_t size;
} systemTable;

static const InstructionTable jumpTable[] = {
    {"", 0b000},
    {"JGT", 0b001},
    {"JEQ", 0b010},
    {"JGE", 0b011},
    {"JLT", 0b100},
    {"JNE", 0b101},
    {"JLE", 0b110},
    {"JMP", 0b111}
};

static const InstructionTable destTable[] = {
    {"",    0b000},
    {"M",   0b001},
    {"D",   0b010},
    {"MD",  0b011},
    {"A",   0b100},
    {"AM",  0b101},
    {"AD",  0b110},
    {"AMD", 0b111},
};

static const InstructionTable compTable[] = {
    {"0",   0b0101010},
    {"1",   0b0111111},
    {"-1",  0b0111010},
    {"D",   0b0001100},
    {"A",   0b0110000},
    {"M",   0b1110000},
    {"!D",  0b0001101},
    {"!A",  0b0110001},
    {"!M",  0b1110001},
    {"-D",  0b0001111},
    {"-A",  0b0110011},
    {"-M",  0b1110011},
    {"D+1", 0b0011111},
    {"A+1", 0b0110111},
    {"M+1", 0b1110111},
    {"D-1", 0b0001110},
    {"A-1", 0b0110010},
    {"M-1", 0b1110010},
    {"D+A", 0b0000010},
    {"D+M", 0b1000010},
    {"D-A", 0b0010011},
    {"D-M", 0b1010011},
    {"A-D", 0b0000111},
    {"M-D", 0b1000111},
    {"D&A", 0b0000000},
    {"D&M", 0b1000000},
    {"D|A", 0b0010101},
    {"D|M", 0b1010101}
};

static const systemEntry HACK_PREDEFINED_SYMBOLS[] = {
    {"SP", 0}, {"LCL", 1}, {"ARG", 2}, {"THIS", 3}, {"THAT", 4},
    {"R0", 0}, {"R1", 1}, {"R2", 2}, {"R3", 3}, {"R4", 4},
    {"R5", 5}, {"R6", 6}, {"R7", 7}, {"R8", 8}, {"R9", 9},
    {"R10", 10}, {"R11", 11}, {"R12", 12}, {"R13", 13}, {"R14", 14}, {"R15", 15},
    {"SCREEN", 16384}, {"KBD", 24576}
};


#define LENGTH_JUMPTABLE sizeof jumpTable / sizeof *jumpTable
#define LENGTH_DESTTABLE sizeof destTable / sizeof *destTable
#define LENGTH_COMPTABLE sizeof compTable / sizeof *compTable

int32_t lookup_genericTable(const InstructionTable *table, size_t tableSize, const char *symbol)
{
    if (symbol == NULL)
    {
        fprintf(stderr, "ERROR: AT %s:Empty symbol", __func__);
        return -1;
    }

    size_t i = 0;
    while (i < tableSize)
    {
        if (strcmp(table[i].symbol, symbol) == 0)
        {
            return table[i].binary;
        }
        i++;
    }
    
   return -1; 
}


int32_t lookup_jumpTable(const char *symbol)
{ 
    return lookup_genericTable(jumpTable, LENGTH_JUMPTABLE, symbol);
}

int32_t lookup_destTable(const char *symbol)
{ 
    return lookup_genericTable(destTable, LENGTH_DESTTABLE, symbol);
}

int32_t lookup_compTable(const char *symbol)
{
    return lookup_genericTable(compTable, LENGTH_COMPTABLE, symbol);
}


// #################################
// system table
void init_systemTable(systemTable *smt)
{
    smt->entry = NULL;
    smt->count = 0;
    smt->size  = 0;
}

void grow_systemTable(systemTable *smt)
{
    size_t newSize = (smt->size == 0) ? 8 : smt->size * 2;

    systemEntry *newEntry = (systemEntry*)realloc(smt->entry, (sizeof *newEntry) * newSize);
    if (newEntry == NULL) 
    {
        fprintf(stderr, "ERROR: allocating space for the system table");
        exit(1);
    }

    smt->size = newSize;
    smt->entry = newEntry;
}

void add_systemEntry(systemTable *smt, const char* symbol, uint16_t address)
{
    if (smt->count >= smt->size) grow_systemTable(smt);

    if (symbol == NULL || symbol[0] == '\0') 
    {
        fprintf(stderr, "ERROR: Provided an empty string to system table");
        exit(1);
    }
    else if (strlen(symbol) >= LABEL_SIZE) 
    {
        fprintf(stderr, "ERROR: Label [%s] is too long\n", symbol);
        exit(1);
    }

    strcpy(smt->entry[smt->count].label, symbol);
    /* 
    memcpy(smt->entry[smt->count].label, symbol, strlen(symbol));
    smt->entry[smt->count].label[strlen(symbol)] = '\0';
    */
    smt->entry[smt->count].address= address;

    smt->count++;
}

int32_t lookup_systemEntry(systemTable *smt, char *symbol)
{
    if (smt->count == 0)
    {
        fprintf(stderr, "ERROR: system table is empty");
        exit(1);
    }

    for (size_t i = 0; i<smt->count; i++)
    {
        if (strcmp(smt->entry[i].label, symbol) == 0)
            return (int32_t)smt->entry[i].address;
    }

    return -1;
}
            
void load_predefined_symbols(systemTable *smt)
{
    size_t count = sizeof(HACK_PREDEFINED_SYMBOLS) / sizeof(HACK_PREDEFINED_SYMBOLS[0]);
    for (size_t i = 0; i < count; i++)
        add_systemEntry(smt, HACK_PREDEFINED_SYMBOLS[i].label, HACK_PREDEFINED_SYMBOLS[i].address);
    
}

void free_systemTable(systemTable *smt)
{
    free(smt->entry);
    smt->count = 0;
    smt->size  = 0;
}

void print_systemTable(systemTable *smt)
{
    if (smt->count == 0) 
    {
        printf("system table is empty");
        return;
    }

    for (size_t i = 0; i<smt->count; i++)
    {
        printf("{%s, %d}\n", smt->entry[i].label, smt->entry[i].address);
    }
    printf("%zu entries\t %zu bytes\n", smt->count, smt->size * sizeof(systemEntry));
}


// ####################################
// generic line
int strip_whitespace(char c)
{
    return c == ' ' ||
           c == '\n' ||
           c == '\t' ||
           c == '\r' ||
           c == '\v';
}

void sanitize_line(char *line)
{
    if (line == NULL)
    {
        fprintf(stderr, "ERROR: Empty string");
        exit(1);
    }

    size_t i = 0;
    size_t j = 0;
    while (line[i] != '\0')
    {
        if (strip_whitespace(line[i])) { i++; continue; }
        if (line[i] == '/' && line[i+1] == '/') break;

        line[j++] = line[i++];
    }

    line[j] = '\0';
}

// function should work on a 'sanitized' line.
// An unsanitized line will classify commented lines as c instructions.
InstructionType instruction_classifier(char *line)
{
    if (line == NULL || line[0] == '\0')
        return INST_EMPTY;  // for empty sanitized lines
    else if (line[0] == '@') 
        return INST_A;
    else if (line[0] == '(' && line[strlen(line) - 1] == ')')
        return INST_LABEL;
    else 
        return INST_C;

}

// ########################################
// A instruction
void extract_a_string(char *line, char *dest)
{
    if (line == NULL || strlen(line) >= A_STRING_SIZE)
    {
        fprintf(stderr, "ERROR: Invalid RAM address: [%s]", line);
        exit(1);
    }
    
    strcpy(dest, line+1);
}

int32_t encode_a_instruction(systemTable *smt, char *line, uint16_t *address)
{
    char aString[A_STRING_SIZE];
    extract_a_string(line, aString);

    int32_t binary = 0;
    char *endptr = NULL;

    binary = strtol(aString, &endptr, 10);

    // Not a number
    if (endptr[0] != '\0')
    {
        if((binary = lookup_systemEntry(smt, aString)) != -1)
        {
            return binary;
        }
        else
        {
            uint16_t returnAddress = *address;
            add_systemEntry(smt, aString, *address);
            (*address++);
            return returnAddress;
        }
    }

    if (binary > 32767) 
    {
        fprintf(stderr, "ERROR: Invalid RAM address [%s]", aString);
        return -1;
    }
    
    return binary;
}

// #########################################
// C instruction
void init_CInstruction(CInstruction *ci)
{
    ci->jump[0] = '\0';
    ci->dest[0] = '\0';
    ci->comp[0] = '\0';
}

void split_c_instruction(CInstruction *out, char *cInst)
{
    init_CInstruction(out);
    char *eql = strchr(cInst, '=');
    char *scl = strchr(cInst, ';');

    if (eql) 
    {
        memcpy(out->dest, cInst, (eql - cInst));
        out->dest[eql - cInst] = '\0';
    }

    char *compStart = (eql != NULL) ? (eql + 1) : cInst;
    char *compEnd = (scl != NULL) ? (scl) : (cInst + strlen(cInst));
    int compLength = compEnd - compStart;

    memcpy(out->comp, compStart, compLength);
    out->comp[compLength] = '\0';

    if (scl)
        strcpy(out->jump, (scl + 1));
}

int32_t encode_c_instruction(char *cInst)
{
    CInstruction out;
    split_c_instruction(&out, cInst);

    int32_t cinstBinary = 0;
    cinstBinary |= lookup_jumpTable(out.jump);
    cinstBinary |= (lookup_destTable(out.dest) << 3);
    cinstBinary |= (lookup_compTable(out.comp) << 6);
    cinstBinary |= (0b111 << 13);

    return cinstBinary;
}


// ############################################
// label
void extract_label(char *line, char *dest)
{
    if (line == NULL)
    {
        fprintf(stderr, "ERROR: Invalid label: [%s]", line);
        exit(1);
    }

    size_t size =  strlen(line);
    if ( size <= 2 || size >= LABEL_SIZE)
    {
        fprintf(stderr, "ERROR: Invalid label: [%s]", line);
        exit(1);
    }

    memcpy(dest, line+1, size-2);
    dest[size-2] = '\0';
}

// ###################
void pass_one(FILE *assemblyFile, systemTable *smt)
{
    char line[256];
    char label[LABEL_SIZE];
    uint16_t ROMaddress = 0;

    while (fgets(line, 256, assemblyFile) != NULL)
    {
        sanitize_line(line);
        InstructionType instType = instruction_classifier(line);

        if (instType == INST_LABEL)
        {
            extract_label(line, label);
            add_systemEntry(smt, label, ROMaddress);
        }
        else if (instType == INST_A || instType == INST_C)
        { 
            ROMaddress += 1;
        }
    }
}

void pass_two(FILE *assemblyFile, FILE *hackFile, systemTable *smt)
{
    char line[256];
    uint16_t RAMaddress = 16;

    while (fgets(line, 256, assemblyFile) != NULL)
    {
        sanitize_line(line);
        InstructionType instType = instruction_classifier(line);

        int32_t output = 0;

        switch (instType)
        {
            case INST_A:
                output = encode_a_instruction(smt, line, &RAMaddress);
                break;
            case INST_C:
                output = encode_c_instruction(line);
                break;
            default:
                continue;
        }
                
        if (output < 0)
        {
            fprintf(stderr, "ERROR: at line %s\n", line);
            fclose(assemblyFile);
            fclose(hackFile);
            exit(1);
        }

        if (instType == INST_A || instType == INST_C)
            fprintf(hackFile, "%016b\n", output);
    }
}



// ############################################
// main
int main(int argc, char **argv)
{
    if (argc != 3) 
    {
        fprintf(stderr, "USAGE: assembler <file.asm> <file.hack>\n");
        return 1;
    }
    
    FILE *assemblyFile = fopen(argv[1], "r");
    if (assemblyFile == NULL)
    {
        fprintf(stderr, "ERROR: assembly file [%s] does not exist\n", argv[1]);
        return 1;
    }


    FILE *hackFile = fopen(argv[2], "w");
    if (hackFile == NULL)
    {
        fprintf(stderr, "ERROR: invalid path [%s]\n", argv[2]);
        return 1;
    }

    systemTable system;
    init_systemTable(&system);
    load_predefined_symbols(&system);

    pass_one(assemblyFile, &system);

    rewind(assemblyFile);

    pass_two(assemblyFile, hackFile, &system);
    
    print_systemTable(&system);

    // cleanup
    free_systemTable(&system);
    fclose(assemblyFile);
    fclose(hackFile);
   
    return 0;
}

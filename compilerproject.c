#include <stdio.h>
#include <ctype.h>
#include <string.h>

#define NUM_STATES 19
#define MAX_LEX 256
#define MAXSTACK 200
#define MAXTOK 200
#define MAXSYM 50

/* ============================================================
   1. LEXER: 19-state DFA (your version)
   ============================================================ */

// ----------------- DFA STATE DEFINITIONS --------------------
enum {
    D0 = 0,   // start
    // Variable name: _ letters+ digit letter
    D1, D2, D3, D4,
    // Number: digits+
    D5,
    // Word: keywords, function names, loop labels, printf, etc.
    D6,
    // Comment: // + [space/letters]*
    D7, D8,
    // Statement terminator: ".."
    D9, D10,
    // Single-char tokens
    D11, // '<'
    D12, // '('
    D13, // ')'
    D14, // '{'
    D15, // '}'
    D16, // ','
    // Other-run (for #include<stdio.h>, +, =, etc.)
    D17,
    DEAD = 18
};

// ----------------- Input classes ----------------------------
enum {
    C_LETTER = 0,
    C_DIGIT,
    C_UNDER,
    C_DOT,
    C_COLON,
    C_SLASH,
    C_LT,
    C_LPAREN,
    C_RPAREN,
    C_LBRACE,
    C_RBRACE,
    C_COMMA,
    C_QUOTE,
    C_PERCENT,
    C_BACKSLASH,
    C_SPACE,
    C_NEWLINE,
    C_OTHER
};

int get_class(int c)
{
    if (isalpha(c)) return C_LETTER;
    if (isdigit(c)) return C_DIGIT;
    if (c == '_')   return C_UNDER;
    if (c == '.')   return C_DOT;
    if (c == ':')   return C_COLON;
    if (c == '/')   return C_SLASH;
    if (c == '<')   return C_LT;
    if (c == '(')   return C_LPAREN;
    if (c == ')')   return C_RPAREN;
    if (c == '{')   return C_LBRACE;
    if (c == '}')   return C_RBRACE;
    if (c == ',')   return C_COMMA;
    if (c == '"')   return C_QUOTE;
    if (c == '%')   return C_PERCENT;
    if (c == '\\')  return C_BACKSLASH;
    if (c == ' ' || c == '\t') return C_SPACE;
    if (c == '\n')  return C_NEWLINE;
    return C_OTHER;  // #, +, =, >, etc.
}

// ----------------- DFA TRANSITION TABLE ---------------------
int next_state[NUM_STATES][18] = {

    /* D0 (start) */
    // L      D       _      .      :      /      <      (      )      {      }      ,      "      %      \      sp     nl     other
    {  D6,   D5,    D1,    D9,   DEAD,   D7,    D11,   D12,   D13,   D14,   D15,   D16,   D17,   D17,   D17,  DEAD,  DEAD,   D17 },

    /* D1: after '_' (variable) – need at least one letter */
    {  D2,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD, DEAD,  DEAD,  DEAD },

    /* D2: variable letters+ (still in letters, or move to digit) */
    {  D2,   D3,   DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD, DEAD,  DEAD,  DEAD },

    /* D3: after digit in variable – require exactly one final letter */
    {  D4,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD,  DEAD, DEAD,  DEAD,  DEAD },

    /* D4: final variable letter – token ends here */
    { DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD },

    /* D5: NUMBER digits+ */
    { DEAD,  D5,  DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD },

    /* D6: WORD (keyword, func name, loop label, printf, etc.) */
    // letters/digits/_/':' allowed, everything else ends token
    {  D6,   D6,   D6,  DEAD,  D6,  DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD },

    /* D7: after first '/' – maybe comment if second '/' */
    { DEAD, DEAD, DEAD, DEAD, DEAD,  D8,  DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD },

    /* D8: COMMENT body – only letters and spaces allowed */
    // letters and spaces loop; newline or other ends
    {  D8,  DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD,  D8,  DEAD, DEAD },

    /* D9: first '.' – must see second '.' for TERM */
    { DEAD, DEAD, DEAD,  D10, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD },

    /* D10: second '.' – TERM, no more chars allowed */
    { DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD },

    /* D11: '<' comparator */
    { DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD },

    /* D12: '(' */
    { DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD },

    /* D13: ')' */
    { DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD },

    /* D14: '{' */
    { DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD },

    /* D15: '}' */
    { DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD },

    /* D16: ',' */
    { DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD },

    /* D17: OTHER-RUN (for #include<stdio.h>, '+', '=', etc) */
    // everything except space/newline continues
    {  D17,  D17,  D17,  D17,  D17,  D17,  D17,  D17,  D17,  D17,  D17,  D17,  D17,  D17,  D17, DEAD, DEAD,  D17 },

    /* DEAD state */
    { DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD, DEAD }
};

// ------------- classify final DFA state into token -----------
const char* classify(int state, const char *lexeme)
{
    // VARIABLE: _ letters+ digit letter
    if (state == D4) return "VARIABLE";

    // NUMBER
    if (state == D5) return "NUMBER";

    // WORD-like: keywords, function names, loop labels, identifiers
    if (state == D6) {
        int len = (int)strlen(lexeme);

        // Keywords
        if (strcmp(lexeme, "int") == 0)    return "TYPE_INT";
        if (strcmp(lexeme, "dec") == 0)    return "TYPE_DEC";
        if (strcmp(lexeme, "while") == 0)  return "WHILE";
        if (strcmp(lexeme, "main") == 0)   return "MAIN";
        if (strcmp(lexeme, "return") == 0) return "RETURN";
        if (strcmp(lexeme, "break") == 0)  return "BREAK";
        if (strcmp(lexeme, "printf") == 0) return "PRINTF";

        // LOOP LABEL: loop_ + letters+ + 2 digits + ':'  (loop_main01:)
        if (strncmp(lexeme, "loop_", 5) == 0) {
            int i = 5;
            if (!isalpha((unsigned char)lexeme[i])) goto not_loop;
            while (isalpha((unsigned char)lexeme[i])) i++;
            if (!isdigit((unsigned char)lexeme[i]))   goto not_loop;
            if (!isdigit((unsigned char)lexeme[i+1])) goto not_loop;
            if (lexeme[i+2] == ':' && lexeme[i+3] == '\0')
                return "LOOP_LABEL";
        }
    not_loop: ;

        // FUNCTION NAME: must end with "Fn" (alphabets only)
        if (len >= 3 && lexeme[len-2]=='F' && lexeme[len-1]=='n') {
            int ok = 1;
            for (int i=0; i<len-2; i++) {
                if (!isalpha((unsigned char)lexeme[i])) { ok = 0; break; }
            }
            if (ok) return "FUNCTION_NAME";
        }

        // Otherwise treat as generic identifier (ignored by parser)
        return "IDENTIFIER";
    }

    // COMMENT
    if (state == D8) return "COMMENT";

    // TERM: ".."
    if (state == D10) return "TERM";

    // Single-character punctuation tokens
    if (state == D11) return "LT";
    if (state == D12) return "LPAREN";
    if (state == D13) return "RPAREN";
    if (state == D14) return "LBRACE";
    if (state == D15) return "RBRACE";
    if (state == D16) return "COMMA";

    // OTHER-RUN (e.g., +, =, #include<stdio.h>, etc.)
    if (state == D17) {
        if (strcmp(lexeme, "+") == 0)  return "PLUS";
        if (strcmp(lexeme, "=") == 0)  return "ASSIGN";
        if (strcmp(lexeme, "#include<stdio.h>") == 0) return "INCLUDE";
        return "OTHER";
    }

    return "UNKNOWN";
}

/* ------------------------------------------------------------
   Convert full program string to token sequence for parser.
   - prints lexical output
   - fills tokens[][MAXSYM] with TOKEN TYPE strings
   - returns number of tokens (excluding final "$" we add here)
   Only tokens in our grammar terminal set are kept.
   ------------------------------------------------------------ */

int is_grammar_token(const char *t)
{
    const char *valid[] = {
        "INCLUDE", "TYPE_INT", "TYPE_DEC", "VARIABLE", "NUMBER",
        "FUNCTION_NAME", "LOOP_LABEL", "WHILE", "PRINTF", "MAIN",
        "RETURN", "BREAK", "TERM", "LT", "LPAREN", "RPAREN",
        "LBRACE", "RBRACE", "COMMA"
    };
    int n = sizeof(valid)/sizeof(valid[0]);
    for (int i=0; i<n; i++)
        if (strcmp(t, valid[i]) == 0) return 1;
    return 0;
}

int lex_program(const char *prog, char tokens[][MAXSYM])
{
    int pos = 0;
    int ntok = 0;
    printf("=== LEXICAL ANALYSIS ===\n");

    while (prog[pos] != '\0') {

        if (prog[pos] == ' ' || prog[pos] == '\t' || prog[pos] == '\n') {
            pos++;
            continue;
        }

        char lex[MAX_LEX] = {0};
        int idx = 0;
        int state = D0;
        int next;
        int j = pos;

        while (prog[j] != '\0' && state != DEAD) {
            int cls = get_class((unsigned char)prog[j]);
            next = next_state[state][cls];
            if (next == DEAD) break;
            lex[idx++] = prog[j++];
            state = next;
        }

        lex[idx] = '\0';
        if (idx == 0) {
            pos++;
            continue;
        }

        const char *type = classify(state, lex);

        // print every token the lexer sees
        printf("%s → %s\n", type, lex);

        // only keep grammar tokens for parser
        if (is_grammar_token(type)) {
            strcpy(tokens[ntok++], type);
            if (ntok >= MAXTOK-2) break; // safety
        }

        pos = j;
    }

    // append end-marker for parser
    strcpy(tokens[ntok++], "$");
    tokens[ntok][0] = '\0'; // sentinel like LL(1).c

    printf("=== END LEXICAL ANALYSIS ===\n\n");
    return ntok;
}

/* ============================================================
   2. PARSER: LL(1) (corrected grammar)
   ============================================================ */

/*
   Nonterminals:
   0  Prog
   1  OptFuncList
   2  Func
   3  Main
   4  Block
   5  StmtList
   6  Stmt
   7  StmtDeclTail   (declaration tail)
   8  WhilePart
   9  Type
   10 RetVal

   Terminals (token types):
   0  INCLUDE
   1  TYPE_INT
   2  TYPE_DEC
   3  VARIABLE
   4  NUMBER
   5  FUNCTION_NAME
   6  LOOP_LABEL
   7  WHILE
   8  PRINTF
   9  MAIN
   10 RETURN
   11 BREAK
   12 TERM
   13 LT
   14 LPAREN
   15 RPAREN
   16 LBRACE
   17 RBRACE
   18 COMMA
   19 $
*/

// ---------------------- Grammar meta ------------------------
char *NT[] = {
    "Prog", "OptFuncList", "Func", "Main", "Block",
    "StmtList", "Stmt", "StmtDeclTail", "WhilePart",
    "Type", "RetVal"
};
#define NNT 11

char *TERMINALS[] = {
    "INCLUDE", "TYPE_INT", "TYPE_DEC", "VARIABLE", "NUMBER",
    "FUNCTION_NAME", "LOOP_LABEL", "WHILE", "PRINTF", "MAIN",
    "RETURN", "BREAK", "TERM", "LT", "LPAREN", "RPAREN",
    "LBRACE", "RBRACE", "COMMA", "$"
};
#define NTER 20

/* Grammar productions (1-based index in comments)

1  Prog        → INCLUDE OptFuncList Main
2  OptFuncList → Func OptFuncList
3  OptFuncList → ε
4  Func        → TYPE_DEC FUNCTION_NAME LPAREN Type VARIABLE RPAREN Block
5  Main        → TYPE_INT MAIN LPAREN RPAREN Block
6  Block       → LBRACE StmtList RBRACE
7  StmtList    → Stmt StmtList
8  StmtList    → ε
9  Stmt        → Type VARIABLE StmtDeclTail
10 Stmt        → RETURN RetVal TERM
11 Stmt        → BREAK TERM
12 Stmt        → LOOP_LABEL WhilePart
13 Stmt        → PRINTF LPAREN VARIABLE RPAREN TERM
14 Stmt        → FUNCTION_NAME LPAREN VARIABLE RPAREN TERM
15 StmtDeclTail→ TERM
16 StmtDeclTail→ NUMBER TERM
17 StmtDeclTail→ VARIABLE NUMBER TERM
18 StmtDeclTail→ FUNCTION_NAME LPAREN VARIABLE RPAREN TERM
19 WhilePart   → WHILE LPAREN Type VARIABLE LT NUMBER TERM RPAREN Block
20 Type        → TYPE_INT
21 Type        → TYPE_DEC
22 RetVal      → VARIABLE
23 RetVal      → NUMBER
*/

char *RHS[] = {
    "INCLUDE OptFuncList Main",                              // 1
    "Func OptFuncList",                                      // 2
    "",                                                      // 3
    "TYPE_DEC FUNCTION_NAME LPAREN Type VARIABLE RPAREN Block", // 4
    "TYPE_INT MAIN LPAREN RPAREN Block",                    // 5
    "LBRACE StmtList RBRACE",                                // 6
    "Stmt StmtList",                                         // 7
    "",                                                      // 8
    "Type VARIABLE StmtDeclTail",                            // 9
    "RETURN RetVal TERM",                                    // 10
    "BREAK TERM",                                            // 11
    "LOOP_LABEL WhilePart",                                  // 12
    "PRINTF LPAREN VARIABLE RPAREN TERM",                    // 13
    "FUNCTION_NAME LPAREN VARIABLE RPAREN TERM",             // 14
    "TERM",                                                  // 15
    "NUMBER TERM",                                           // 16
    "VARIABLE NUMBER TERM",                                  // 17
    "FUNCTION_NAME LPAREN VARIABLE RPAREN TERM",             // 18
    "WHILE LPAREN Type VARIABLE LT NUMBER TERM RPAREN Block",// 19
    "TYPE_INT",                                              // 20
    "TYPE_DEC",                                              // 21
    "VARIABLE",                                              // 22
    "NUMBER"                                                 // 23
};

// LL(1) table: nonterminal x terminal -> production index
int TABLE[NNT][NTER] = {
    /* Prog (0) */
    { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },

    /* OptFuncList (1) */
    // FIRST(Func) = {TYPE_DEC}, FOLLOW(OptFuncList) = {TYPE_INT}
    { 0, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },

    /* Func (2) */
    // starts only with TYPE_DEC
    { 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },

    /* Main (3) */
    // starts with TYPE_INT
    { 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },

    /* Block (4) */
    // starts with LBRACE
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0 },

    /* StmtList (5) */
    // FIRST(Stmt) = {TYPE_INT, TYPE_DEC, RETURN, BREAK, LOOP_LABEL, PRINTF, FUNCTION_NAME}
    // FOLLOW(StmtList) = {RBRACE}
    { 0, 7, 7, 0, 0, 7, 7, 0, 7, 0, 7, 7, 0, 0, 0, 0, 0, 8, 0, 0 },

    /* Stmt (6) */
    // 9..14
    { 0, 9, 9, 0, 0,14,12, 0,13, 0,10,11, 0, 0, 0, 0, 0, 0, 0, 0 },

    /* StmtDeclTail (7) */
    // 15..18
    { 0, 0, 0,17,16,18, 0, 0, 0, 0, 0, 0,15, 0, 0, 0, 0, 0, 0, 0 },

    /* WhilePart (8) */
    // 19
    { 0, 0, 0, 0, 0, 0, 0,19, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },

    /* Type (9) */
    // 20,21
    { 0,20,21, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },

    /* RetVal (10) */
    // 22,23
    { 0, 0, 0,22,23, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
};

/* ---------------------- Stack for parser ------------------- */
char stack[MAXSTACK][MAXSYM];
int top = -1;
void push(char *s){ strcpy(stack[++top], s); }
char* pop(){ return (top>=0)?stack[top--]:NULL; }

void print_stack(){
    printf("[");
    for(int i=top;i>=0;i--){
        printf("%s",stack[i]);
        if(i>0) printf(", ");
    }
    printf("]");
}

/* ---------------------- Helpers ---------------------------- */
int find_nt(char *x){
    for(int i=0;i<NNT;i++)
        if(strcmp(NT[i],x)==0) return i;
    return -1;
}
int find_t(char *x){
    for(int i=0;i<NTER;i++)
        if(strcmp(TERMINALS[i],x)==0) return i;
    return -1;
}

/* ============================================================
   3. MAIN: run lexer, then LL(1) parser
   ============================================================ */

int main(){
    char program[4096];
    char line[512];

    program[0] = '\0';

    printf("Enter program (Ctrl+D to end):\n");
    while(fgets(line,sizeof(line),stdin)){
        strcat(program, line);
    }

    // 1) LEXING
    char input[MAXTOK][MAXSYM];
    int n = lex_program(program, input);

    printf("\nTokens for parser:\n");
    for(int i=0;i<n;i++) printf("%s ", input[i]);
    printf("\n\n");

    // 2) PARSING (LL(1))
    top = -1;
    push("$");
    push(NT[0]); // start symbol "Prog"
    int ip=0;

    printf("%-25s %-12s %-12s %-25s\n","Stack","Lookahead","Top","Production Applied");
    printf("--------------------------------------------------------------------------\n");

    while(top>=0){
        char X[MAXSYM];
        strcpy(X, pop());

        char *a = input[ip];

        printf("%-25s %-12s %-12s ","", a, X);

        int tindex = find_t(X);

        if(tindex != -1){ // X is terminal
            if(strcmp(X,a)==0){
                printf("%-25s\n","match");
                ip++;
            } else {
                printf("REJECTED (terminal mismatch)\n");
                return 0;
            }
            print_stack(); printf("\n");
            continue;
        }

        int ntindex = find_nt(X);
        int aindex = find_t(a);

        if(ntindex == -1 || aindex == -1){
            printf("REJECTED (unknown symbol %s or token %s)\n", X, a);
            return 0;
        }

        int prod = TABLE[ntindex][aindex];

        if(prod == 0){
            printf("REJECTED\nNo rule for (%s, %s)\n", X, a);
            return 0;
        }

        if(strlen(RHS[prod-1]) == 0)
            printf("%-25s\n","epsilon");
        else
            printf("%-25s\n", RHS[prod-1]);

        if(strlen(RHS[prod-1]) > 0){
            char temp[200];
            strcpy(temp, RHS[prod-1]);
            char *p = strtok(temp, " ");
            char symbols[20][MAXSYM];
            int k=0;
            while(p){
                strcpy(symbols[k++], p);
                p = strtok(NULL," ");
            }
            for(int i=k-1; i>=0; i--) push(symbols[i]);
        }
        print_stack(); printf("\n");
    }

    // if finally stack empty and input consumed, ACCEPTED
    if(strcmp(input[ip],"")==0 || strcmp(input[ip], "$")==0)
        printf("\nACCEPTED\n");
    else
        printf("\nREJECTED: input not fully consumed (next token: %s)\n", input[ip]);

    return 0;
}

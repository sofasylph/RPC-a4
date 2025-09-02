// === file: rpn_core_v1.c — Reverse-Polish Notation Calculator Core

// === API signature: int rpn_eval(const char *expr, double *out);

// === include important header files such as stdlib.h, string.h, math.h, etc.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include <errno.h>

// === define constants
#define MAX_STACK_CAPACITY 1000
#define MAX_ERROR_MESSAGE_LENGTH 256
// === define M_PI and M_E
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef M_E
#define M_E 2.71828182845904523536
#endif

// === define global variables
static double stack[MAX_STACK_CAPACITY]; // Stack for RPN evaluation
static int stack_index = 0; // Index for the next free slot in the stack

// === Supported tokens: + - * / pow ^ % | sin cos tan | ln log | sqrt | ! | constants pi e hence implemented
// === static int push(double x)
// ---- push x onto stack[], return 0; if full return ERANGE

static int push(double x) {
    if (stack_index >= MAX_STACK_CAPACITY) {
        return ERANGE; // Stack overflow
    }
    stack[stack_index++] = x;
    return 0; // Success
}
// === static double pop(void)
// ---- pop top value from stack[], return it; if empty return 0.0 and set errno to ERANGE

static double pop(void) {
    if (stack_index <= 0) {
        errno = ERANGE; // Stack underflow
        return 0.0;
    }
    return stack[--stack_index]; // Return the top value and decrement stack index
}
// === static double factorial(double x)
// ---- return x!; if x < 0 or x > 20, set errno to ERANGE 
// ---- if x is not an integer, set errno to EDOM
// ---- if x is 0, return 1.0

static double factorial(double x) {
    if (x < 0 || x > 20 || floor(x) != x) {
        errno = EDOM; // Invalid argument for factorial
        return 1.0;
    }
    double result = 1.0;
    for (int i = 2; i <= (int)x; ++i) {
        result *= i;
    }
    return result;
}


// === static int apply_unary(const char *op, double *a)
// === static int apply_binary(const char *op, double *a, double *b)

static int apply_unary(const char *op, double *a);
static int apply_binary(const char *op, double *a, double *b);

// === implement apply_unary: handle sin,cos,tan,exp,ln,log,sqrt,!, set errno on bad domain

static int apply_unary(const char *op, double *a) {
    if (strcmp(op, "sin") == 0) {
        *a = sin(*a);
    } else if (strcmp(op, "cos") == 0) {
        *a = cos(*a);
    } else if (strcmp(op, "tan") == 0) {
        *a = tan(*a);
    } else if (strcmp(op, "exp") == 0) {
        *a = exp(*a);
    } else if (strcmp(op, "ln") == 0 || strcmp(op, "log") == 0) {
        if (*a <= 0) {
            errno = EDOM; // Invalid domain for log
            return -1;
        }
        *a = log(*a);
    } else if (strcmp(op, "sqrt") == 0) {
        if (*a < 0) {
            errno = EDOM; // Invalid domain for sqrt
            return -1;
        }
        *a = sqrt(*a);
    } else if (strcmp(op, "!") == 0) {
        *a = factorial(*a);
    } else {
        return -1; // Unknown unary operator
    }
    return 0; // Success
}

// === implement apply_binary: handle +,-,*,/,^,% and set errno on bad domain

static int apply_binary(const char *op, double *a, double *b) {
    switch (op[0]) {
        case '+':
            *a += *b;
            break;
        case '-':
            *a -= *b;
            break;
        case '*':
            *a *= *b;
            break;
        case '/':
            if (*b == 0.0) {
                errno = EDOM; // Division by zero
                return -1;
            }
            *a /= *b;
            break;
        case '^':
            *a = pow(*a, *b);
            break;
        case '%':
            if (*b == 0.0) {
                errno = EDOM; // Modulus by zero
                return -1;
            }
            *a = fmod(*a, *b);
            break;
        default:
            return -1; // Unknown binary operator
    }
    return 0; // Success
}



// === static void process_token(const char *tok)
// ---- if is_number(tok): push(strtod(tok, NULL)); return;
// ---- else if strcmp(tok,"pi")==0: push(M_PI); return;
// ---- else if strcmp(tok,"e")==0: push(M_E); return;
// ---- else if apply_unary(tok, &val)==0: push(val); return;
// ---- else {
// ------ double b,a;
// ------ if (st_pop(&s,&b)!=0 || st_pop(&s,&a)!=0) { errno=ERANGE; return; }
// ------ if (apply_binary(tok,&a,&b)!=0) return;
// ------ push(a); return;
// ---- }
// ---- errno = EINVAL; return;




static void process_token(const char *tok) {
    char *endptr;
    double val;

    // Check if the token is a number
    if (isdigit(tok[0]) || (tok[0] == '-' && isdigit(tok[1]))) {
        push(strtod(tok, &endptr));
        return;
    }

    // Check for constants
    if (strcmp(tok, "pi") == 0) {
        push(M_PI);
        return;
    }
    if (strcmp(tok, "e") == 0) {
        push(M_E);
        return;
    }

    // Check for unary operations
    if (apply_unary(tok, &val) == 0) {
        push(val);
        return;
    }

    // Handle binary operations
    double b, a;
    if (stack_index < 2) { // Ensure there are at least two operands
        errno = ERANGE;
        return;
    }
    b = pop();
    a = pop();
    if (apply_binary(tok, &a, &b) == 0) {
        push(a);
        return;
    }

    // If no valid operation is found, set errno
    errno = EINVAL;
    return;
}

// === implement strdup if missing: allocate and copy a null-terminated string

// === static char *strdup(const char *s)
// ---- if s is NULL, return NULL; allocate memory for new string
// ---- copy s to new string, null-terminate it, return it

static char *strdup(const char *s) {
    if (s == NULL) {
        return NULL;
    }
    size_t len = strlen(s) + 1;
    char *copy = (char *)malloc(len);
    if (copy == NULL) {
        return NULL; // Memory allocation failed
    }
    memcpy(copy, s, len);
    return copy; // Return the new string
}

// === static int tokenize(const char *expr, char tokens[][MAX_ERROR_MESSAGE_LENGTH], int max_tokens) 
static int tokenize(const char *expr, char tokens[][MAX_ERROR_MESSAGE_LENGTH], int max_tokens) {
    int i = 0;
    char *expr_copy = strdup(expr);
    char *token = strtok(expr_copy, " \t\n");
    
    while (token != NULL && i < max_tokens) {
        strncpy(tokens[i], token, MAX_ERROR_MESSAGE_LENGTH - 1);
        tokens[i][MAX_ERROR_MESSAGE_LENGTH - 1] = '\0';
        i++;
        token = strtok(NULL, " \t\n");
    }
    
    free(expr_copy);
    return i;
}

// === now we implement a static void function to evaluate the lines called evaluate_line which has (const char *expr, char *out, size_t outSz)

static void evaluate_line(const char *expr, char *out, size_t outSz){

// ---- reset state: stack_index = 0; errno = 0;

    stack_index = 0;
    errno = 0;

// ---- declare char buf[1024]; strncpy(buf, expr, sizeof buf-1); buf[sizeof buf-1] = '\0';

char buf[1024];
strncpy(buf, expr, sizeof buf - 1);
buf[sizeof buf - 1] = '\0';

// ---- tokenize buf into char tokens[][MAX_ERROR_MESSAGE_LENGTH] and int n via tokenize()

char tokens[MAX_STACK_CAPACITY][MAX_ERROR_MESSAGE_LENGTH];
int n = tokenize(buf, tokens, MAX_STACK_CAPACITY);

// ---- for (int i = 0; i < n; i++) process_token(tokens[i]);

for (int i = 0; i < n; i++) {
        process_token(tokens[i]);
    }

// ---- if (errno) snprintf(out, outSz, "ERROR: %s", strerror(errno)); return;

if (errno) {
        snprintf(out, outSz, "ERROR: %s", strerror(errno));
        return;
    }

// ---- else if (stack_index != 1) snprintf(out, outSz, "ERROR: invalid expression"); return;

if (stack_index != 1) {
        snprintf(out, outSz, "ERROR: invalid expression");
        return;
    }

// ---- else snprintf(out, outSz, "ANSWER: %.3f", pop()); return;

else {
        snprintf(out, outSz, "ANSWER: %.3f", pop());
        return;
    }
}

// === tiny test harness so you can compile and run rpn_v1 using first #ifdef RPN_CORE_TEST

#ifdef RPN_CORE_TEST

// === int main(void)
// ---- declare char line[1024], out[256];


int main(void) {
    char line[1024], out[256];

// ---- while (fgets(line, sizeof line, stdin)) {
// ------ call evaluate_line(line, out, sizeof out);

// ------ call printf("%s\n", out);

// ---- }

    while (fgets(line, sizeof line, stdin)) {
        evaluate_line(line, out, sizeof out);
        printf("%s\n", out);
    }
// ---- return 0;

    return 0;
}

// === #endif

#endif // RPN_CORE_TEST
// === end of file: rpn_core_v1.c

// === end of file
























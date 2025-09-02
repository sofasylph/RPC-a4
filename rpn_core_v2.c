// === file: rpn_core_v2.c — Robust Reverse-Polish Notation Calculator Core

// === API signature: int rpn_eval(const char *expr, double *out);
// ---- returns 0 on success; on error returns an errno-style codE

// === firstly we include the libraries stdio, stdlib, string, ctype, math, errno

#include <stdio.h>
#include <stdlib.h> 
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <errno.h>

// === define constants
// ---- we define M_PI and M_E if not already defined
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef M_E
#define M_E 2.71828182845904523536
#endif

// == next we define the constants such as INITIAL_STACK_CAPACITY, STACK_GROWTH_FACTOR

#define INITIAL_STACK_CAPACITY 1000
#define STACK_GROWTH_FACTOR 2

// next we code a typedef struct for the stack, use *v for the stack pointer, and size_t and cap for the size and capacity

typedef struct {
    double *v; // Pointer to the stack array
    size_t size; // Current number of elements in the stack
    size_t cap; // Current capacity of the stack
} Stack;

// === moving onto the static int st_init(Stack *s, size_t cap);
// ---- we allocate s->v with cap doubles; set s->n=0, s->cap=cap; return ENOMEM on OOM
// ---- return 0 on success


static int st_init(Stack *s, size_t cap) {
    s->v = (double *)malloc(cap * sizeof(double)); // Allocate memory for the stack
    if (s->v == NULL) {
        return ENOMEM; // Memory allocation failed
    }
    s->size = 0; // Initialize size to 0
    s->cap = cap; // Set capacity
    return 0; // Success
}

// === now we setup the push using static int st_push(Stack *s, double x);
// ---- if the s->n==s->cap, realloc s->v to cap*2 doubles; it should return ENOMEM on OOM; or else store x at s->v[s->n++] and return 0

static int st_push(Stack *s, double x) {
    if (s->size == s->cap) { // Check if the stack is full
        size_t new_cap = s->cap * STACK_GROWTH_FACTOR; // Calculate new capacity
        double *new_v = (double *)realloc(s->v, new_cap * sizeof(double)); // Reallocate memory
        if (new_v == NULL) {
            return ENOMEM; // Memory allocation failed
        }
        s->v = new_v; // Update stack pointer
        s->cap = new_cap; // Update capacity
    }
    s->v[s->size++] = x; // Push the value onto the stack and increment size
    return 0; // Success
}

// === now we setup the pop using static int st_pop(Stack *s, double *out);
// ---- if s->n==0 return ERANGE; else *out=s->v[--s->n]; return 0


static int st_pop(Stack *s, double *out) {
    if (s->size == 0) {
        return ERANGE; // Stack underflow
    }
    *out = s->v[--s->size]; // Pop the value and decrement size
    return 0; // Success
}

// === now we setup the st_free using static void st_free(Stack *s);
// ---- free s->v, set s->n=0, s->cap=0

static void st_free(Stack *s) {
    free(s->v); // Free the stack memory
    s->size = 0; // Reset size
    s->cap = 0; // Reset capacity
}

// === static int next_token(const char **p, char *tok, size_t cap);
// ---- skip leading whitespace; if **p=='\0' return 0; else copy up to next whitespace into tok (max cap-1 chars), null-terminate, advance *p, return 1

// ---- if **p is not a valid token, set errno to EINVAL and return -1

static int next_token(const char **p, char *tok, size_t cap) {
    while (isspace(**p)) { // Skip leading whitespace
        (*p)++;
    }
    if (**p == '\0') {
        return 0; // End of string
    }
    size_t len = 0;
    while (**p && !isspace(**p) && len < cap - 1) { // Copy until whitespace or end of string
        tok[len++] = **p;
        (*p)++;
    }
    tok[len] = '\0'; // Null-terminate the token
    return 1; // Token found
}

// === static int apply_unary(const char *op, double *a);
// ---- support sin, cos, tan, exp, ln, log10, sqrt, !; for each check domain/range (EDOM/ERANGE); on success update *a and return 0; on error set errno and return nonzero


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
    } else if (strcmp(op, "log10") == 0) {
        if (*a <= 0) {
            errno = EDOM; // Invalid domain for log10
            return -1;
        }
        *a = log10(*a);
    } else if (strcmp(op, "sqrt") == 0) {
        if (*a < 0) {
            errno = EDOM; // Invalid domain for sqrt
            return -1;
        }
        *a = sqrt(*a);
    } else if (strcmp(op, "!") == 0) { // Factorial
        if (*a < 0 || floor(*a) != *a || *a > 20) { // Check domain/range
            errno = EDOM; // Invalid argument for factorial
            return -1;
        }
        double result = 1.0;
        for (int i = 2; i <= (int)(*a); ++i) {
            result *= i;
        }
        *a = result;
    } else {
        errno = EINVAL; // Invalid operation
        return -1;
    }
    return 0; // Success
}

// === static int apply_binary(const char *op, double *a, double *b);
// ---- support +, -, *, /, pow, %; check divide-by-zero, 0^0, overflow via isfinite (EDOM/ERANGE); on success *a = result and return 0; on error set errno and return nonzero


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
            if (*a == 0.0 && *b == 0.0) {
                errno = EDOM; // 0^0 is undefined
                return -1;
            }
            *a = pow(*a, *b);
            if (!isfinite(*a)) {
                errno = ERANGE; // Overflow
                return -1;
            }
            break;
        case '%':
            if (*b == 0.0) {
                errno = EDOM; // Modulus by zero
                return -1;
            }
            *a = fmod(*a, *b);
            break;
        default:
            errno = EINVAL; // Unknown binary operator
            return -1;
    }
    return 0; // Success
}

// === rpn_eval: evaluate an RPN expression, errno-style API
// === signature: int rpn_eval(const char *expr, double *out)
// ---- returns 0 on success; on error returns an errno-style code

// ---- set up a dynamic Stack s; if st_init fails, return errno

// ---- we write the main scan loop: const char *p = expr; char tok[64]; over here

// ---- while (next_token(&p, tok, sizeof tok) > 0) {
// ------ if is_number(tok): push(strtod(tok, NULL)); return;
// ------ else if strcmp(tok,"pi")==0: push(M_PI); return;
// ------ else if strcmp(tok,"e")==0: push(M_E); return;
// ------ else if apply_unary(tok, &val)==0: push(val); return;
// ------ else {
// -------- double b,a;
// -------- if (st_pop(&s,&b)!=0 || st_pop(&s,&a)!=0) { errno=ERANGE; return; }
// -------- if (apply_binary(tok,&a,&b)!=0) return;
// -------- push(a); return;
// ------ }
// ------ errno = EINVAL; return;


/* === rpn_eval: evaluate a whitespace-separated RPN string
     API: int rpn_eval(const char *expr, double *out)
     returns 0 on success; otherwise an errno-style code             */
     int rpn_eval(const char *expr, double *out)
     {
         /* ---- create a dynamic stack; abort on ENOMEM ---------------- */
         Stack s;
         if (st_init(&s, INITIAL_STACK_CAPACITY) != 0)
             return errno;                       /* ENOMEM from malloc */
     
         const char *p = expr;
         char  tok[64];
     
         /* ---- scan each token ---------------------------------------- */
         while (next_token(&p, tok, sizeof tok) > 0) {
     
             errno = 0;                          /* clear stale error   */
     
             /* 1️⃣ number ------------------------------------------------ */
             if (isdigit(tok[0]) || (tok[0] == '-' && isdigit(tok[1]))) {
                 st_push(&s, strtod(tok, NULL));
                 continue;
             }
     
             /* 2️⃣ constants -------------------------------------------- */
             if (strcmp(tok, "pi") == 0) { st_push(&s, M_PI); continue; }
             if (strcmp(tok, "e")  == 0) { st_push(&s, M_E ); continue; }
     
             /* 3️⃣ unary operator --------------------------------------- */
             double probe;
             if (apply_unary(tok, &probe) == 0) {       /* token *is* unary */
                 double tmp;
                 if (st_pop(&s, &tmp) != 0) {           /* need one operand */
                     errno = ERANGE;                    /* stack underflow  */
                     break;
                 }
                 if (apply_unary(tok, &tmp) != 0)       /* domain / range   */
                     break;
                 st_push(&s, tmp);
                 continue;
             }
     
             /* 4️⃣ binary fallback -------------------------------------- */
             errno = 0;                                /* clear stale error */
             double b, a;
             if (st_pop(&s, &b) != 0 || st_pop(&s, &a) != 0) {
                 errno = ERANGE;                       /* stack underflow   */
                 break;
             }
             if (apply_binary(tok, &a, &b) != 0)       /* may set errno     */
                 break;
             st_push(&s, a);
             continue;
         }
     
         /* ---- after loop: success or error --------------------------- */
         if (errno != 0) {                /* any math / stack error */
             st_free(&s);
             return errno;
         }
         if (s.size != 1) {               /* leftover operands      */
             st_free(&s);
             return ENOTEMPTY;
         }
     
         *out = s.v[0];                   /* final answer           */
         st_free(&s);
         return 0;
     }
     
// === now we write the #ifdef RPN_CORE_TEST
// === int main(void);
// ---- declare char line[1024], out[256];
// === // loop over stdin
// ---- while(fgets(line,sizeof line,stdin)) {
// ------ rpn_eval(line,(double*)&out /*or call evaluate_line if you wrap*/);
// ------ printf("%s\n",out);
// ---- }

// === // exit 0
// ---- return 0;


#ifdef RPN_CORE_TEST

int main(void) {
    char line[1024], out[256];
    
    // Loop over standard input
    while (fgets(line, sizeof(line), stdin)) {
        double result;
        int err = rpn_eval(line, &result); // Call rpn_eval to evaluate the expression
        if (err == 0) {
            snprintf(out, sizeof(out), "ANSWER: %.3f", result); // Format the result
        } else {
            snprintf(out, sizeof(out), "ERROR: %s", strerror(err)); // Format the error message
        }
        printf("%s\n", out); // Print the output
    }
// === // exit
// ---- return 0;

    return 0; // Success
}
// === #endif
// === end of file: rpn_core_v2.c

#endif // RPN_CORE_TEST
// === end of file
















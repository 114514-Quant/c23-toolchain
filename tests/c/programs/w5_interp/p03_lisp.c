// p03_lisp.c -- a miniature Lisp interpreter over cons cells.
// FEATURES: lang.prog.interpreter lang.func.recursion lang.decl.union
// MODE: run
// EXIT: 0
// ORACLE: any
//
// Supports: integer atoms, (quote x), (if c a b), (define name expr),
// (lambda (params) body), (a b c ...) application, car/cdr/cons/atom/null?,
// + - * / < and user-defined recursive functions.  The driver evaluates a
// fixed script and prints one line per top-level result.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { TINT, TSYM, TCONS, TNIL, TFUN } Type;

typedef struct Obj Obj;
typedef struct { char name[16]; Obj *val; } Binding;

struct Obj {
    Type type;
    long num;                 /* TINT */
    char sym[16];             /* TSYM */
    Obj *car, *cdr;           /* TCONS */
    char params[8][16];       /* TFUN */
    int nparams;
    Obj *body;
    Binding env[16];
    int nbind;
    Obj *parent;
};

static Obj *nil;
static Obj *true_o;
static Obj *global_env;
static int cells;

static Obj *alloc(void) {
    Obj *o = malloc(sizeof(Obj));
    if (!o) { printf("oom\n"); exit(1); }
    cells++;
    return o;
}

static Obj *mkint(long v) { Obj *o = alloc(); o->type = TINT; o->num = v; return o; }
static Obj *mksym(const char *s) { Obj *o = alloc(); o->type = TSYM; strcpy(o->sym, s); return o; }
static Obj *cons(Obj *a, Obj *d) { Obj *o = alloc(); o->type = TCONS; o->car = a; o->cdr = d; return o; }

static Obj *env_lookup(Obj *env, const char *name) {
    for (Obj *e = env; e; e = e->parent)
        for (int i = 0; i < e->nbind; i++)
            if (strcmp(e->env[i].name, name) == 0) return e->env[i].val;
    return 0;
}

static void env_bind(Obj *env, const char *name, Obj *val) {
    for (int i = 0; i < env->nbind; i++) {
        if (strcmp(env->env[i].name, name) == 0) { env->env[i].val = val; return; }
    }
    if (env->nbind < 16) {
        strcpy(env->env[env->nbind].name, name);
        env->env[env->nbind].val = val;
        env->nbind++;
    }
}

/* ---- reader: parse one s-expression from a cursor ---- */

static const char *skip_ws(const char *s) {
    while (*s == ' ' || *s == '\t' || *s == '\n') s++;
    return s;
}

static Obj *read_expr(const char **ps);

static Obj *read_list(const char **ps) {
    *ps = skip_ws(*ps);
    if (**ps == ')') { (*ps)++; return nil; }
    Obj *head = 0, **tail = &head;
    while (**ps && **ps != ')') {
        Obj *e = read_expr(ps);
        if (!e) return 0;
        Obj *cell = cons(e, nil);
        *tail = cell;
        tail = &cell->cdr;
        *ps = skip_ws(*ps);
    }
    if (**ps == ')') (*ps)++;
    return head;
}

static Obj *read_expr(const char **ps) {
    *ps = skip_ws(*ps);
    if (**ps == '(') { (*ps)++; return read_list(ps); }
    if (**ps == ')' || **ps == 0) return 0;
    if ((**ps == '-' && (*ps)[1] >= '0' && (*ps)[1] <= '9') || (**ps >= '0' && **ps <= '9')) {
        int neg = 0;
        if (**ps == '-') { neg = 1; (*ps)++; }
        long v = 0;
        while (**ps >= '0' && **ps <= '9') { v = v * 10 + (**ps - '0'); (*ps)++; }
        return mkint(neg ? -v : v);
    }
    char buf[16];
    int i = 0;
    while (**ps && **ps != ' ' && **ps != '\t' && **ps != '\n' && **ps != '(' && **ps != ')' && i < 15)
        buf[i++] = *(*ps)++;
    buf[i] = 0;
    return mksym(buf);
}

/* ---- printer ---- */

static void print_obj(Obj *o) {
    if (!o) { printf("#<undef>"); return; }
    switch (o->type) {
    case TINT: printf("%ld", o->num); break;
    case TSYM: printf("%s", o->sym); break;
    case TNIL: printf("()"); break;
    case TFUN: printf("#<function>"); break;
    case TCONS: {
        printf("(");
        print_obj(o->car);
        Obj *rest = o->cdr;
        while (rest && rest->type == TCONS) { printf(" "); print_obj(rest->car); rest = rest->cdr; }
        if (rest && rest != nil) { printf(" . "); print_obj(rest); }
        printf(")");
        break;
    }
    }
}

/* ---- evaluator ---- */

static Obj *eval(Obj *o, Obj *env);

static Obj *eval_body(Obj *o, Obj *env) {
    Obj *last = nil;
    for (Obj *c = o; c && c->type == TCONS; c = c->cdr)
        last = eval(c->car, env);
    return last;
}

static Obj *eval(Obj *o, Obj *env) {
    if (!o) return nil;
    if (o->type == TINT || o->type == TNIL) return o;
    if (o->type == TSYM) {
        Obj *v = env_lookup(env, o->sym);
        return v ? v : nil;
    }
    /* list form */
    Obj *head = o->car;
    if (head->type == TSYM) {
        const char *op = head->sym;
        if (strcmp(op, "quote") == 0) return o->cdr->car;
        if (strcmp(op, "if") == 0) {
            Obj *c = eval(o->cdr->car, env);
            int truth = (c != nil) && !(c->type == TINT && c->num == 0);
            if (truth)
                return eval(o->cdr->cdr->car, env);
            return (o->cdr->cdr->cdr && o->cdr->cdr->cdr != nil)
                       ? eval(o->cdr->cdr->cdr->car, env) : nil;
        }
        if (strcmp(op, "define") == 0) {
            Obj *target = o->cdr->car;
            if (target->type == TCONS) {
                /* (define (name params...) body...) */
                Obj *f = alloc();
                f->type = TFUN;
                f->body = o->cdr->cdr;
                f->parent = env;
                f->nparams = 0;
                for (Obj *c = target->cdr; c && c->type == TCONS && f->nparams < 8; c = c->cdr)
                    strcpy(f->params[f->nparams++], c->car->sym);
                env_bind(env, target->car->sym, f);
                return nil;
            }
            Obj *v = eval(o->cdr->cdr->car, env);
            env_bind(env, target->sym, v);
            return nil;
        }
        if (strcmp(op, "car") == 0) {
            Obj *v = eval(o->cdr->car, env);
            return (v && v->type == TCONS) ? v->car : nil;
        }
        if (strcmp(op, "cdr") == 0) {
            Obj *v = eval(o->cdr->car, env);
            return (v && v->type == TCONS) ? v->cdr : nil;
        }
        if (strcmp(op, "cons") == 0) {
            Obj *a = eval(o->cdr->car, env);
            Obj *d = eval(o->cdr->cdr->car, env);
            return cons(a, d);
        }
        if (strcmp(op, "atom") == 0) {
            Obj *v = eval(o->cdr->car, env);
            return (v->type == TCONS) ? nil : true_o;
        }
        if (strcmp(op, "null") == 0) {
            Obj *v = eval(o->cdr->car, env);
            return (v == nil) ? true_o : nil;
        }
        if (strcmp(op, "+") == 0 || strcmp(op, "-") == 0 || strcmp(op, "*") == 0 ||
            strcmp(op, "/") == 0 || strcmp(op, "mod") == 0 || strcmp(op, "<") == 0) {
            long a = eval(o->cdr->car, env)->num;
            long b = eval(o->cdr->cdr->car, env)->num;
            switch (op[0]) {
            case '+': return mkint(a + b);
            case '-': return mkint(a - b);
            case '*': return mkint(a * b);
            case '<': return (a < b) ? true_o : nil;
            case 'm': return mkint(a % b);
            default:
                if (b == 0) { printf("div0\n"); return nil; }
                return mkint(a / b);
            }
        }
        if (strcmp(op, "lambda") == 0) {
            Obj *f = alloc();
            f->type = TFUN;
            f->body = o->cdr->cdr;
            f->parent = env;
            Obj *pl = o->cdr->car;
            f->nparams = 0;
            for (Obj *c = pl; c && c->type == TCONS && f->nparams < 8; c = c->cdr)
                strcpy(f->params[f->nparams++], c->car->sym);
            return f;
        }
    }
    /* application */
    Obj *f = eval(head, env);
    if (!f || f->type != TFUN) return nil;
    Obj *call = alloc();
    call->type = TNIL;
    call->nbind = 0;
    call->parent = f->parent;
    Obj *arg = o->cdr;
    for (int i = 0; i < f->nparams; i++, arg = arg->cdr)
        env_bind(call, f->params[i], eval(arg->car, env));
    return eval_body(f->body, call);
}

int main(void) {
    nil = alloc(); nil->type = TNIL; nil->num = 0;
    true_o = mkint(1);
    global_env = alloc(); global_env->type = TNIL; global_env->nbind = 0; global_env->parent = 0;

    static const char *script[] = {
        "(define x 10)",
        "(define y 4)",
        "(+ x y)",
        "(* (+ x 1) (- y 2))",
        "(define (sq n) (* n n))",
        "(sq 12)",
        "(define (fact n) (if (< n 2) 1 (* n (fact (- n 1)))))",
        "(fact 8)",
        "(define (fib n) (if (< n 2) n (+ (fib (- n 1)) (fib (- n 2)))))",
        "(fib 12)",
        "(cons 1 (cons 2 (cons 3 nil)))",
        "(car (cdr (cons 1 (cons 2 nil))))",
        "(define (len l) (if (null l) 0 (+ 1 (len (cdr l)))))",
        "(len (cons 9 (cons 8 (cons 7 (cons 6 nil)))))",
        "(< 3 4)",
        "(atom 5)",
        "(mod 37 5)",
        "(/ 100 8)",
    };
    for (unsigned i = 0; i < sizeof(script) / sizeof(script[0]); i++) {
        const char *s = script[i];
        Obj *e = read_expr(&s);
        Obj *r = eval(e, global_env);
        print_obj(r);
        printf("\n");
    }
    printf("cells %d\n", cells);
    return 0;
}

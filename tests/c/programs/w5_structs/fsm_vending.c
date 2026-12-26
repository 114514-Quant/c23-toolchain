// FEATURES: lang.decl.struct lang.decl.enum lang.decl.func-ptr lang.expr.member
// FEATURES: lang.func.func-pointer-call lang.init.array lang.init.designated
// FEATURES: lang.stmt.switch lang.stmt.if lang.expr.arith lang.decl.static-assert
// MODE: run
// EXIT: 0
// ORACLE: any
/* A vending machine modeled as an explicit finite state machine: a
 * transition table of {state, event, next} rows, action routines picked from
 * a function-pointer table, and a machine struct carrying credit, stock and
 * a coin bank. A fixed event script drives the trace. */
#include <stdio.h>
#include <string.h>

typedef enum { S_IDLE, S_PAID, S_VEND, S_ERR, S_COUNT } State;
typedef enum { E_NICKEL, E_DIME, E_QUARTER, E_SELECT, E_REFUND, E_COUNT } Event;
_Static_assert(S_COUNT == 4, "four states");
_Static_assert(E_COUNT == 5, "five events");

typedef struct { int price; int stock; } Slot;

typedef struct {
  State state;
  int credit;              /* cents inserted, not yet spent */
  int bank;                /* cents kept from completed sales */
  int returned;            /* cents handed back via refunds */
  Slot slots[3];
} Machine;

typedef void (*Action)(Machine *, int arg);

typedef struct {
  State from;
  Event ev;
  State next;
  Action act;
  int arg;
} Rule;

/* --- actions; each prints one trace line --------------------------------- */

static void act_noop(Machine *m, int arg) { (void)m; (void)arg; }

static void act_add_credit(Machine *m, int arg) {
  m->credit += arg;
  printf("  credit now %d\n", m->credit);
}

static void act_reject(Machine *m, int arg) {
  m->returned += arg;
  printf("  rejected %d (returned total %d)\n", arg, m->returned);
}

static void act_vend(Machine *m, int arg) {
  Slot *s = &m->slots[arg];
  if (s->stock == 0) {
    printf("  slot %d empty, refund %d\n", arg, m->credit);
    m->returned += m->credit;
    m->credit = 0;
    return;
  }
  s->stock--;
  m->bank += s->price;
  int change = m->credit - s->price;
  m->returned += change;
  m->credit = 0;
  printf("slot %d vended, change %d, bank %d\n", arg, change, m->bank);
}

static void act_refund(Machine *m, int arg) {
  (void)arg;
  printf("  refund %d\n", m->credit);
  m->returned += m->credit;
  m->credit = 0;
}

/* --- transition table ----------------------------------------------------- */

static const Rule RULES[] = {
    {S_IDLE, E_NICKEL,  S_PAID, act_add_credit, 5},
    {S_IDLE, E_DIME,    S_PAID, act_add_credit, 10},
    {S_IDLE, E_QUARTER, S_PAID, act_add_credit, 25},
    {S_IDLE, E_SELECT,  S_IDLE, act_noop,       0},
    {S_IDLE, E_REFUND,  S_IDLE, act_refund,     0},
    {S_PAID, E_NICKEL,  S_PAID, act_add_credit, 5},
    {S_PAID, E_DIME,    S_PAID, act_add_credit, 10},
    {S_PAID, E_QUARTER, S_PAID, act_add_credit, 25},
    {S_PAID, E_SELECT,  S_IDLE, act_vend,       0},   /* arg patched at runtime */
    {S_PAID, E_REFUND,  S_IDLE, act_refund,     0},
};

static const char *state_name(State s) {
  switch (s) {
  case S_IDLE: return "IDLE";
  case S_PAID: return "PAID";
  case S_VEND: return "VEND";
  case S_ERR:  return "ERR";
  default:     return "?";
  }
}

static const char *event_name(Event e) {
  switch (e) {
  case E_NICKEL:  return "NICKEL";
  case E_DIME:    return "DIME";
  case E_QUARTER: return "QUARTER";
  case E_SELECT:  return "SELECT";
  case E_REFUND:  return "REFUND";
  default:        return "?";
  }
}

static void step(Machine *m, Event ev, int arg) {
  const Rule *hit = 0;
  for (unsigned i = 0; i < sizeof RULES / sizeof RULES[0]; i++) {
    if (RULES[i].from == m->state && RULES[i].ev == ev) { hit = &RULES[i]; break; }
  }
  printf("state=%-4s event=%-7s", state_name(m->state), event_name(ev));
  if (!hit) {
    printf(" -> (no rule, error)\n");
    m->state = S_ERR;
    return;
  }
  int eff_arg = (hit->act == act_vend) ? arg : hit->arg;
  m->state = hit->next;
  printf(" -> %-4s\n", state_name(hit->next));
  hit->act(m, eff_arg);
}

int main(void) {
  Machine m;
  memset(&m, 0, sizeof m);
  m.state = S_IDLE;
  m.slots[0] = (Slot){ .price = 30, .stock = 2 };
  m.slots[1] = (Slot){ .price = 45, .stock = 1 };
  m.slots[2] = (Slot){ .price = 25, .stock = 0 };

  /* script: buy slot 0 with exact change, overpay slot 1, hit the empty
   * slot 2, then refund the leftover credit */
  Event script[] = { E_QUARTER, E_NICKEL, E_SELECT, E_QUARTER, E_QUARTER,
                     E_SELECT,  E_DIME,   E_REFUND };
  int sel[]       = { 0,        0,        0,        1,         1,
                      2,        2,        0 };
  for (unsigned i = 0; i < sizeof script / sizeof script[0]; i++)
    step(&m, script[i], sel[i]);

  printf("== final ==\n");
  printf("state=%s credit=%d bank=%d returned=%d\n",
         state_name(m.state), m.credit, m.bank, m.returned);
  for (int i = 0; i < 3; i++)
    printf("slot %d: price=%d stock=%d\n", i, m.slots[i].price, m.slots[i].stock);
  printf("rules=%zu machine=%zu bytes\n", sizeof RULES / sizeof RULES[0], sizeof m);
  return 0;
}

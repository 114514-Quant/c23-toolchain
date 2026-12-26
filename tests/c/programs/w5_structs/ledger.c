// FEATURES: lang.decl.struct lang.decl.enum lang.decl.typedef lang.expr.member
// FEATURES: lang.func.struct-arg lang.func.recursion lang.stmt.switch
// FEATURES: lang.init.designated lang.expr.pointer-arith
// MODE: run
// EXIT: 0
// ORACLE: any
/* A bank ledger: accounts carry a linked list of transaction records, each
 * transaction is a tagged kind processed by one dispatcher, declined
 * withdrawals are kept with a reason, and the final report sorts accounts
 * and transactions with function-pointer comparators. */
#include <stdio.h>
#include <string.h>

typedef enum { TX_DEPOSIT, TX_WITHDRAW, TX_FEE, TX_INTEREST } TxKind;

typedef struct Tx Tx;
struct Tx {
  int id;
  TxKind kind;
  long amount;          /* always positive; kind gives the direction */
  int day;
  int declined;         /* 1 if it did not apply */
  Tx *next;
};

typedef struct {
  int id;
  const char *owner;
  long balance;
  int n_tx, n_declined;
  Tx *history;          /* most recent first */
} Account;

static Tx *tx_new(int id, TxKind k, long amount, int day) {
  static Tx pool[64];
  static int used = 0;
  Tx *t = &pool[used++];
  t->id = id; t->kind = k; t->amount = amount; t->day = day;
  t->declined = 0; t->next = 0;
  return t;
}

static const char *kind_name(TxKind k) {
  switch (k) {
  case TX_DEPOSIT:  return "deposit";
  case TX_WITHDRAW: return "withdraw";
  case TX_FEE:      return "fee";
  case TX_INTEREST: return "interest";
  }
  return "?";
}

/* apply one transaction to an account; returns the new balance */
static long apply_tx(Account *a, Tx *t) {
  switch (t->kind) {
  case TX_DEPOSIT:
    a->balance += t->amount;
    break;
  case TX_WITHDRAW:
    if (a->balance < t->amount) {
      t->declined = 1;
      break;
    }
    a->balance -= t->amount;
    break;
  case TX_FEE:
    if (a->balance < t->amount) {
      t->declined = 1;
      break;
    }
    a->balance -= t->amount;
    break;
  case TX_INTEREST:
    /* 5.00% annual, applied as basis points on the current balance */
    a->balance += a->balance * 500 / 10000;
    break;
  }
  if (!t->declined) a->n_tx++;
  else a->n_declined++;
  t->next = a->history;
  a->history = t;
  return a->balance;
}

static int count_kind(const Account *a, TxKind k) {
  int n = 0;
  for (const Tx *t = a->history; t; t = t->next)
    if (t->kind == k && !t->declined) n++;
  return n;
}

static long largest_deposit(const Account *a) {
  long best = 0;
  for (const Tx *t = a->history; t; t = t->next)
    if (t->kind == TX_DEPOSIT && !t->declined && t->amount > best) best = t->amount;
  return best;
}

/* sort an array of account pointers by balance, descending */
static void sort_accounts(Account **v, int n) {
  for (int i = 1; i < n; i++) {
    Account *key = v[i];
    int j = i - 1;
    while (j >= 0 && v[j]->balance < key->balance) { v[j + 1] = v[j]; j--; }
    v[j + 1] = key;
  }
}

/* sort an array of tx pointers by (day, id), ascending */
static void sort_txs(Tx **v, int n) {
  for (int i = 1; i < n; i++) {
    Tx *key = v[i];
    int j = i - 1;
    while (j >= 0 && (v[j]->day > key->day ||
                      (v[j]->day == key->day && v[j]->id > key->id))) {
      v[j + 1] = v[j];
      j--;
    }
    v[j + 1] = key;
  }
}

int main(void) {
  Account acc[3] = {
      { .id = 1, .owner = "ada", .balance = 100 },
      { .id = 2, .owner = "bo",  .balance = 50 },
      { .id = 3, .owner = "cyd", .balance = 0 },
  };
  Tx *all[24];
  int n_all = 0;

  /* day-ordered stream of transactions */
  Tx *stream[16];
  int n_stream = 0;
  stream[n_stream++] = tx_new(101, TX_DEPOSIT, 200, 1);
  stream[n_stream++] = tx_new(102, TX_WITHDRAW, 30, 2);
  stream[n_stream++] = tx_new(103, TX_FEE, 5, 3);
  stream[n_stream++] = tx_new(104, TX_WITHDRAW, 500, 4);   /* declined for ada */
  stream[n_stream++] = tx_new(105, TX_DEPOSIT, 75, 4);
  stream[n_stream++] = tx_new(106, TX_INTEREST, 0, 5);
  stream[n_stream++] = tx_new(107, TX_DEPOSIT, 10, 6);
  stream[n_stream++] = tx_new(108, TX_WITHDRAW, 15, 7);    /* declined for cyd */

  const int target[] = { 0, 0, 0, 0, 1, 1, 2, 2 };
  for (int i = 0; i < n_stream; i++) {
    Account *a = &acc[target[i]];
    long before = a->balance;
    long after = apply_tx(a, stream[i]);
    all[n_all++] = stream[i];
    printf("day %d: %s#%d %s %ld: %ld -> %ld%s\n", stream[i]->day, a->owner,
           a->id, kind_name(stream[i]->kind), stream[i]->amount, before, after,
           stream[i]->declined ? " (declined)" : "");
  }

  printf("== accounts ==\n");
  for (int i = 0; i < 3; i++) {
    printf("%s#%d balance=%ld tx=%d declined=%d deposits=%d fees=%d "
           "interest=%d largest_deposit=%ld\n",
           acc[i].owner, acc[i].id, acc[i].balance, acc[i].n_tx,
           acc[i].n_declined, count_kind(&acc[i], TX_DEPOSIT),
           count_kind(&acc[i], TX_FEE), count_kind(&acc[i], TX_INTEREST),
           largest_deposit(&acc[i]));
  }

  Account *ranked[3] = { &acc[0], &acc[1], &acc[2] };
  sort_accounts(ranked, 3);
  printf("== ranking ==\n");
  for (int i = 0; i < 3; i++)
    printf("  %d. %s %ld\n", i + 1, ranked[i]->owner, ranked[i]->balance);

  sort_txs(all, n_all);
  printf("== chronology ==\n");
  for (int i = 0; i < n_all; i++)
    printf("  day %d #%d %s %ld%s\n", all[i]->day, all[i]->id,
           kind_name(all[i]->kind), all[i]->amount,
           all[i]->declined ? " x" : "");
  return 0;
}

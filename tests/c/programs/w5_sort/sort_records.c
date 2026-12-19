// FEATURES: lang.prog.sort lang.decl.struct lang.func.func-pointer-call lang.expr.member
// MODE: run
// EXIT: 0
// ORACLE: any
// Multi-key record sort: employees ordered by department ascending, salary
// descending, then name ascending. The merge sort takes the comparator as a
// function pointer; a stability audit checks that full ties keep input order.
#include <string.h>
#include <stdio.h>

typedef struct {
  int dept;
  int salary;
  const char *name;
  int id;
} Emp;

typedef int (*Cmp)(const Emp *a, const Emp *b);

static int by_dept_salary_name(const Emp *a, const Emp *b) {
  if (a->dept != b->dept)
    return a->dept < b->dept ? -1 : 1;
  if (a->salary != b->salary)
    return a->salary > b->salary ? -1 : 1;
  int c = strcmp(a->name, b->name);
  if (c != 0)
    return c < 0 ? -1 : 1;
  return 0;
}

static int by_salary(const Emp *a, const Emp *b) {
  if (a->salary != b->salary)
    return a->salary < b->salary ? -1 : 1;
  return 0;
}

static void merge_sort_emp(Emp *v, Emp *tmp, unsigned lo, unsigned hi, Cmp cmp) {
  if (hi - lo < 2)
    return;
  unsigned mid = lo + (hi - lo) / 2;
  merge_sort_emp(v, tmp, lo, mid, cmp);
  merge_sort_emp(v, tmp, mid, hi, cmp);
  unsigned i = lo, j = mid, k = lo;
  while (i < mid && j < hi) {
    int c = cmp(&v[i], &v[j]);
    tmp[k++] = (c <= 0) ? v[i++] : v[j++];
  }
  while (i < mid)
    tmp[k++] = v[i++];
  while (j < hi)
    tmp[k++] = v[j++];
  for (unsigned t = lo; t < hi; t++)
    v[t] = tmp[t];
}

static int is_sorted_by(const Emp *v, unsigned n, Cmp cmp) {
  for (unsigned i = 0; i + 1 < n; i++)
    if (cmp(&v[i], &v[i + 1]) > 0)
      return 0;
  return 1;
}

/* ids strictly increasing inside every block of fully equal records */
static int ties_keep_order(const Emp *v, unsigned n, Cmp cmp) {
  for (unsigned i = 0; i + 1 < n; i++) {
    if (cmp(&v[i], &v[i + 1]) == 0 && v[i].id > v[i + 1].id)
      return 0;
  }
  return 1;
}

static void print_all(const Emp *v, unsigned n) {
  for (unsigned i = 0; i < n; i++)
    printf("  dept=%d salary=%5d %-8s id=%d\n", v[i].dept, v[i].salary, v[i].name,
           v[i].id);
}

int main(void) {
  static Emp in[14] = {
      {2, 51, "tara", 0},  {0, 70, "omar", 1},  {1, 45, "belle", 2},
      {2, 51, "xu", 3},    {0, 70, "ada", 4},   {3, 33, "nils", 5},
      {1, 45, "ivan", 6},  {2, 62, "petra", 7}, {0, 55, "mia", 8},
      {3, 33, "abel", 9},  {1, 58, "rose", 10}, {2, 51, "lena", 11},
      {0, 70, "bo", 12},   {3, 40, "tariq", 13}};
  Emp work[14], tmp[14];
  for (unsigned i = 0; i < 14; i++)
    work[i] = in[i];

  merge_sort_emp(work, tmp, 0, 14, by_salary);
  printf("by salary only:\n");
  print_all(work, 14);
  printf("sorted=%d\n", is_sorted_by(work, 14, by_salary));

  for (unsigned i = 0; i < 14; i++)
    work[i] = in[i];
  merge_sort_emp(work, tmp, 0, 14, by_dept_salary_name);
  printf("by dept, salary desc, name:\n");
  print_all(work, 14);
  printf("sorted=%d stable=%d\n", is_sorted_by(work, 14, by_dept_salary_name),
         ties_keep_order(work, 14, by_dept_salary_name));

  printf("dept=2 salary=51 ids:");
  for (unsigned i = 0; i < 14; i++)
    if (work[i].dept == 2 && work[i].salary == 51)
      printf(" %d", work[i].id);
  printf("\n");
  return 0;
}

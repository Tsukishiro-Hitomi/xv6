#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/riscv.h"
#include "user/user.h"

static void
show(char *tag, struct vminfo *q, int n)
{
  printf("%s\n", tag);
  for(int i = 0; i < n; i++)
    printf("  va=0x%lx flags=%d refs=%d\n",
           q[i].va, q[i].flags, q[i].refs);
}

int
main(void)
{
  struct vminfo q[2];
  char *p = vmreserve(2);
  if(p == (char*)-1)
    exit(1);

  if(vmquery(p, 2, q) < 0)
    exit(1);
  show("reserved", q, 2);

  p[0] = 7;
  if(vmquery(p, 2, q) < 0)
    exit(1);
  show("after-first-write", q, 2);

  printf("bad-align=%d\n", vmquery(p + 1, 1, q));
  printf("bad-n=%d\n", vmquery(p, 0, q));
  printf("bad-out=%d\n", vmquery(p, 1, (struct vminfo*)MAXVA));
  exit(0);
}

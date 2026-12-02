#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/riscv.h"
#include "user/user.h"

static void
fail(char *s)
{
  printf("FAIL: %s\n", s);
  exit(1);
}

int
main(void)
{
  struct vminfo q[1];
  char *p = vmreserve(1);
  if(p == (char*)-1)
    fail("reserve");
  p[0] = 7;

  int pid = fork();
  if(pid < 0)
    fail("fork");
  if(pid == 0){
    vmquery(p, 1, q);
    printf("child-before flags=%d refs=%d\n", q[0].flags, q[0].refs);
    p[0] = 9;
    vmquery(p, 1, q);
    printf("child-after flags=%d refs=%d value=%d\n",
           q[0].flags, q[0].refs, p[0]);
    exit(0);
  }

  int status;
  wait(&status);
  if(status != 0 || p[0] != 7)
    fail("parent isolation");
  vmquery(p, 1, q);
  printf("parent-kept flags=%d refs=%d value=%d\n",
         q[0].flags, q[0].refs, p[0]);
  p[0] = 8;
  vmquery(p, 1, q);
  printf("parent-after flags=%d refs=%d value=%d\n",
         q[0].flags, q[0].refs, p[0]);
  printf("cow_test: OK\n");
  exit(0);
}

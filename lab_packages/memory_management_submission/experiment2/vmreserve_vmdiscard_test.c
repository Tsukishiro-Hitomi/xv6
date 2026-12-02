#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/riscv.h"
#include "user/user.h"

int
main(void)
{
  struct vminfo q[2];
  char *p = vmreserve(2);
  if(p == (char*)-1)
    exit(1);
  vmquery(p, 2, q);
  printf("before flags=%d,%d\n", q[0].flags, q[1].flags);

  p[0] = 7;
  printf("first-read=%d\n", p[0]);
  vmquery(p, 2, q);
  printf("mapped flags=%d,%d\n", q[0].flags, q[1].flags);

  if(vmdiscard(p, 1) < 0)
    exit(1);
  vmquery(p, 2, q);
  printf("discard flags=%d,%d\n", q[0].flags, q[1].flags);
  printf(" reread=%d\n", p[0]);

  int fds[2];
  pipe(fds);
  write(fds[1], "abcd", 4);
  read(fds[0], p + PGSIZE - 2, 4);
  if(p[PGSIZE-2] != 'a' || p[PGSIZE-1] != 'b' ||
     p[PGSIZE] != 'c' || p[PGSIZE+1] != 'd')
    exit(1);
  printf("cross=abcd\n");
  close(fds[0]);
  close(fds[1]);
  exit(0);
}

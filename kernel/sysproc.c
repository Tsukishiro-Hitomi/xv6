#include "types.h"
#include "riscv.h"
#include "param.h"
#include "defs.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  exit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return fork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return wait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int n;

  argint(0, &n);
  addr = myproc()->sz;
  if(growproc(n) < 0)
    return -1;
  return addr;
}

uint64
sys_sleep(void)
{
  int n;
  uint ticks0;


  argint(0, &n);
  if(n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}


#ifdef LAB_PGTBL
int
sys_pgpte(void)
{
  uint64 va;
  struct proc *p;  

  p = myproc();
  argaddr(0, &va);
  pte_t *pte = pgpte(p->pagetable, va);
  if(pte != 0) {
      return (uint64) *pte;
  }
  return 0;
}
#endif

#ifdef LAB_PGTBL
int
sys_kpgtbl(void)
{
  struct proc *p;  

  p = myproc();
  vmprint(p->pagetable);
  return 0;
}
#endif


#ifdef LAB_PGTBL
uint64
sys_vmquery(void)
{
  uint64 start;
  int n;
  uint64 out;

  argaddr(0, &start);
  argint(1, &n);
  argaddr(2, &out);

  if (start % PGSIZE != 0) {
    return -1;
  }

  if (n < 1 || n > 64) {
    return -1;
  }

  if (start >= MAXVA || n * PGSIZE > MAXVA - start) {
    return -1;
  }

  struct vminfo results[64];
  struct proc *p;
  p = myproc();

  for (int i = 0; i < n; i++) {
    uint64 va = i * PGSIZE + start;
    pte_t* pte = walk(p->pagetable, va, 0);
    results[i].va = va;

    if (pte == 0 || ((*pte & PTE_V) == 0)) {
      results[i].flags = 0;
      results[i].refs = 0;
    } else {
      results[i].flags = *pte & (PTE_V | PTE_R | PTE_W | PTE_X | PTE_U | PTE_COW);
      if(va == TRAMPOLINE)
        results[i].refs = 0;
      else
        results[i].refs = krefcount((void*)PTE2PA(*pte));
    }

    if (copyout(p->pagetable, out + i * sizeof(struct vminfo), (char*)&results[i], sizeof(struct vminfo)) != 0) {
      return -1;
    }
  }

  return 0;
}
#endif


#ifdef LAB_PGTBL
uint64
sys_vmreserve(void)
{
  int n;
  argint(0, &n);

  if (n < 1 || n > 256) {
    return -1;
  }

  struct proc *p;
  p = myproc();

  uint64 old_sz = p->sz;
  uint64 start = PGROUNDUP(old_sz);
  if(start > TRAPFRAME || (uint64)n > (TRAPFRAME - start) / PGSIZE) {
    return -1;
  }
  uint64 new_sz = start + PGSIZE * n;

  p->sz = new_sz;
  return start;
}
#endif

#ifdef LAB_PGTBL
uint64
sys_vmdiscard(void)
{
  uint64 start;
  int n;
  struct proc *p = myproc();

  argaddr(0, &start);
  argint(1, &n);
  if(start % PGSIZE != 0 || n < 1 || n > 256)
    return -1;
  if(start < p->heapbase || start >= p->sz)
    return -1;
  if((uint64)n > (p->sz - start) / PGSIZE)
    return -1;

  // Validate the whole range before changing any PTE.
  for(int i = 0; i < n; i++){
    uint64 va = start + (uint64)i * PGSIZE;
    pte_t *pte = walk(p->pagetable, va, 0);
    if(pte != 0 && (*pte & PTE_V)){
      if((*pte & PTE_U) == 0 || (*pte & PTE_W) == 0)
        return -1;
    }
  }

  uvmunmap(p->pagetable, start, n, 1);
  sfence_vma();
  return 0;
}
#endif


uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

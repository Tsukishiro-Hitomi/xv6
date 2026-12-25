#include "kernel/types.h"
#include "kernel/fsinfo.h"
#include "user/user.h"

int
main(void)
{
  struct fsinfo info;

  if(fsinfo(&info) < 0){
    fprintf(2, "fsinfo: system call failed\n");
    exit(1);
  }

  printf("Total data blocks: %u\n", info.total_blocks);
  printf("Free data blocks: %u\n", info.free_blocks);
  printf("Total usable inodes: %u\n", info.total_inodes);
  printf("Free inodes: %u\n", info.free_inodes);

  if(info.free_blocks > info.total_blocks || info.free_inodes > info.total_inodes){
    fprintf(2, "fsinfo: invalid resource counts\n");
    exit(1);
  }
  exit(0);
}

// File system counters shared by the kernel and user programs.
struct fsinfo {
  uint total_blocks;
  uint free_blocks;
  uint total_inodes;
  uint free_inodes;
};

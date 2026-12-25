#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define TESTFILE "bigcheck.tmp"

static uint expected[BSIZE / sizeof(uint)];
static uint actual[BSIZE / sizeof(uint)];

// Every word identifies its block and offset, including beyond block 255.
static void
pattern(uint block)
{
  for(uint i = 0; i < BSIZE / sizeof(uint); i++)
    expected[i] = (block * (BSIZE / sizeof(uint)) + i) ^ 0x5a5aa5a5;
}

static void
fail(int fd, char *operation, uint block)
{
  fprintf(2, "bigcheck: %s failed at block %u\n", operation, block);
  if(fd >= 0)
    close(fd);
  unlink(TESTFILE);
  exit(1);
}

static void
usage(void)
{
  fprintf(2, "usage: bigcheck blocks [pause] (1-%u)\n", (uint)MAXFILE);
  exit(1);
}

int
main(int argc, char **argv)
{
  struct stat st;
  uint blocks = 0;
  if(argc < 2 || argc > 3 || (argc == 3 && strcmp(argv[2], "pause") != 0))
    usage();
  for(char *s = argv[1]; *s; s++){
    if(*s < '0' || *s > '9')
      usage();
    blocks = blocks * 10 + (*s - '0');
    if(blocks > MAXFILE)
      usage();
  }
  if(blocks == 0)
    usage();

  if(stat(TESTFILE, &st) == 0){
    fprintf(2, "bigcheck: %s already exists\n", TESTFILE);
    exit(1);
  }
  int fd = open(TESTFILE, O_CREATE | O_WRONLY);
  if(fd < 0){
    fprintf(2, "bigcheck: cannot create %s\n", TESTFILE);
    exit(1);
  }
  for(uint b = 0; b < blocks; b++){
    pattern(b);
    if(write(fd, expected, BSIZE) != BSIZE)
      fail(fd, "write", b);
  }
  if(blocks == MAXFILE && write(fd, expected, 1) != -1)
    fail(fd, "file size limit", blocks);
  close(fd);

  fd = open(TESTFILE, O_RDONLY);
  if(fd < 0 || fstat(fd, &st) < 0 || st.size != blocks * BSIZE)
    fail(fd, "reopen or size check", blocks);
  for(uint b = 0; b < blocks; b++){
    pattern(b);
    if(read(fd, actual, BSIZE) != BSIZE || memcmp(actual, expected, BSIZE))
      fail(fd, "read or compare", b);
  }
  if(read(fd, actual, 1) != 0)
    fail(fd, "EOF check", blocks);
  close(fd);

  // Let the optional host-side checker inspect the on-disk allocation.
  if(argc == 3){
    char c;
    printf("bigcheck: verified, press Enter to unlink\n");
    if(read(0, &c, 1) != 1)
      fail(-1, "pause", blocks);
  }
  if(unlink(TESTFILE) < 0 || stat(TESTFILE, &st) == 0){
    fprintf(2, "bigcheck: unlink failed\n");
    exit(1);
  }
  printf("bigcheck: PASS %u blocks\n", blocks);
  exit(0);
}

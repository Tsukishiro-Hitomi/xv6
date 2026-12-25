#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

// Use a fresh directory so the test never overwrites existing user files.
#define DIR "symlinktest"
#define A DIR "/a.txt"
#define B DIR "/b.txt"
#define C DIR "/c.txt"
#define D DIR "/d.txt"
#define X DIR "/x.txt"
#define Y DIR "/y.txt"

static void
check(int ok, char *what)
{
  if(!ok){
    fprintf(2, "symlinkcheck: FAILED: %s\n", what);
    exit(1);
  }
}

// Check the inode type and the entire contents of the opened object.
static uint
verify(char *path, int flags, short type, char *expected)
{
  struct stat st;
  char buf[32];
  int fd = open(path, flags);
  check(fd >= 0, path);
  check(fstat(fd, &st) == 0 && st.type == type, "inode type");
  int n = read(fd, buf, sizeof(buf));
  check(n == strlen(expected) && memcmp(buf, expected, n) == 0, "contents");
  check(close(fd) == 0, "close");
  return st.ino;
}

int
main(void)
{
  check(mkdir(DIR) == 0, "create test directory");
  int fd = open(A, O_CREATE | O_WRONLY);
  check(fd >= 0 && write(fd, "hello", 5) == 5, "write a.txt");
  check(close(fd) == 0, "close a.txt");
  uint file = verify(A, O_RDONLY, T_FILE, "hello");

  check(symlink("a.txt", B) == 0, "create b.txt");
  check(verify(B, O_RDONLY, T_FILE, "hello") == file, "follow b.txt");
  printf("symlinkcheck: basic ok\n");

  check(verify(B, O_NOFOLLOW, T_SYMLINK, "a.txt") != file, "link inode");
  printf("symlinkcheck: nofollow ok\n");

  check(symlink("b.txt", C) == 0, "create c.txt");
  check(verify(C, O_RDONLY, T_FILE, "hello") == file, "follow c.txt");
  printf("symlinkcheck: chain ok\n");

  check(symlink("missing.txt", D) == 0, "create dangling link");
  check(open(D, O_RDONLY) == -1, "open missing target");
  verify(D, O_NOFOLLOW, T_SYMLINK, "missing.txt");
  printf("symlinkcheck: dangling ok\n");

  check(symlink("y.txt", X) == 0 && symlink("x.txt", Y) == 0, "create cycle");
  check(open(X, O_RDONLY) == -1 && open(Y, O_RDONLY) == -1, "reject cycle");
  printf("symlinkcheck: cycle ok\n");

  check(unlink(B) == 0 && open(B, O_NOFOLLOW) == -1, "remove b.txt");
  check(verify(A, O_RDONLY, T_FILE, "hello") == file, "preserve a.txt");
  check(open(C, O_RDONLY) == -1, "broken chain");
  printf("symlinkcheck: unlink ok\n");

  check(unlink(A) == 0 && unlink(C) == 0 && unlink(D) == 0 &&
        unlink(X) == 0 && unlink(Y) == 0 && unlink(DIR) == 0, "cleanup");
  printf("symlinkcheck: ALL TESTS PASSED\n");
  exit(0);
}

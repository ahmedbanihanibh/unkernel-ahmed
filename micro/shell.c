// SPDX-License-Identifier: GPL-2.0-or-later
// MicroLinux 64: freestanding AArch64 Linux shell.
// No libc, CRT, or external command execution in this first milestone.
typedef unsigned long usize;
typedef unsigned long u64;

#define SYS_read       63
#define SYS_write      64
#define SYS_openat     56
#define SYS_close      57
#define SYS_getdents64 61
#define SYS_chdir      49
#define SYS_getcwd     17
#define SYS_mkdirat    34
#define SYS_unlinkat   35
#define SYS_uname      160
#define SYS_getpid     172
#define SYS_exit       93

#define AT_FDCWD       (-100)
#define O_RDONLY       0
#define O_WRONLY       1
#define O_CREAT        64
#define O_DIRECTORY   65536
#define MODE_FILE      0644
#define LINE_MAX       256
#define ARGS_MAX       16
#define DIRBUF_SIZE    2048

static inline long syscall6(long n, long a, long b, long c,
                            long d, long e, long f) {
  register long x0 __asm__("x0") = a;
  register long x1 __asm__("x1") = b;
  register long x2 __asm__("x2") = c;
  register long x3 __asm__("x3") = d;
  register long x4 __asm__("x4") = e;
  register long x5 __asm__("x5") = f;
  register long x8 __asm__("x8") = n;
  __asm__ volatile("svc 0"
    : "+r"(x0)
    : "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5), "r"(x8)
    : "memory", "cc");
  return x0;
}
static inline long syscall3(long n, long a, long b, long c) {
  return syscall6(n, a, b, c, 0, 0, 0);
}
static inline long syscall1(long n, long a) {
  return syscall6(n, a, 0, 0, 0, 0, 0);
}
static usize str_len(const char *s) {
  usize n = 0;
  while (s[n]) ++n;
  return n;
}
static int str_eq(const char *a, const char *b) {
  while (*a && *a == *b) { ++a; ++b; }
  return *a == *b;
}
static void write_n(const char *s, usize n) {
  while (n) {
    long r = syscall3(SYS_write, 1, (long)s, (long)n);
    if (r <= 0) return;
    s += r;
    n -= (usize)r;
  }
}
static void puts(const char *s) { write_n(s, str_len(s)); }
static void error(const char *s) { puts(s); puts("\n"); }
static int is_space(char c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

/* Whitespace tokenizer with single/double quotes and backslash escapes. */
static int tokenize(char *line, char **argv) {
  char *r = line, *w = line;
  int argc = 0;
  while (*r) {
    while (is_space(*r)) ++r;
    if (!*r) break;
    if (argc == ARGS_MAX) {
      error("ml64sh: too many arguments (maximum 16)");
      return -1;
    }
    argv[argc++] = w;
    char quote = 0;
    while (*r && (quote || !is_space(*r))) {
      char c = *r++;
      if (quote) {
        if (c == quote) quote = 0;
        else if (c == '\\' && quote == '"' && *r) *w++ = *r++;
        else *w++ = c;
      } else if (c == '\'' || c == '"') quote = c;
      else if (c == '\\' && *r) *w++ = *r++;
      else *w++ = c;
    }
    if (quote) { error("ml64sh: unmatched quote"); return -1; }
    while (is_space(*r)) ++r;
    *w++ = 0;
  }
  argv[argc] = (char *)0;
  return argc;
}
static void prompt(void) {
  char cwd[128];
  long n = syscall3(SYS_getcwd, (long)cwd, (long)sizeof(cwd), 0);
  if (n > 0) write_n(cwd, (usize)n - 1);
  else puts("?");
  puts(" # ");
}
struct linux_dirent64 {
  u64 ino;
  long off;
  unsigned short reclen;
  unsigned char type;
  char name[];
};
static void command_ls(const char *path) {
  long fd = syscall6(SYS_openat, AT_FDCWD, (long)path,
                     O_RDONLY | O_DIRECTORY, 0, 0, 0);
  if (fd < 0) { error("ls: cannot open directory"); return; }
  char buf[DIRBUF_SIZE];
  for (;;) {
    long n = syscall3(SYS_getdents64, fd, (long)buf, sizeof(buf));
    if (n <= 0) break;
    for (long pos = 0; pos < n;) {
      struct linux_dirent64 *d = (struct linux_dirent64 *)(buf + pos);
      if (!str_eq(d->name, ".") && !str_eq(d->name, "..")) {
        puts(d->name);
        if (d->type == 4) puts("/");
        puts("  ");
      }
      if (!d->reclen) break;
      pos += d->reclen;
    }
  }
  puts("\n");
  syscall1(SYS_close, fd);
}
static void command_cat(const char *path) {
  long fd = syscall6(SYS_openat, AT_FDCWD, (long)path, O_RDONLY, 0, 0, 0);
  if (fd < 0) { error("cat: cannot open file"); return; }
  char buf[512];
  for (;;) {
    long n = syscall3(SYS_read, fd, (long)buf, sizeof(buf));
    if (n <= 0) break;
    write_n(buf, (usize)n);
  }
  syscall1(SYS_close, fd);
}
static void run_command(int argc, char **v) {
  if (!argc) return;
  if (str_eq(v[0], "help")) {
    puts("MicroLinux 64 shell (built-ins only)\n");
    puts("help echo pwd cd ls cat mkdir touch rm clear uname exit\n");
  } else if (str_eq(v[0], "echo")) {
    for (int i = 1; i < argc; ++i) {
      if (i > 1) puts(" ");
      puts(v[i]);
    }
    puts("\n");
  } else if (str_eq(v[0], "pwd")) {
    char cwd[128];
    long n = syscall3(SYS_getcwd, (long)cwd, (long)sizeof(cwd), 0);
    if (n > 0) write_n(cwd, (usize)n);
    else error("pwd: getcwd failed");
  } else if (str_eq(v[0], "cd")) {
    const char *p = argc > 1 ? v[1] : "/";
    if (syscall1(SYS_chdir, (long)p) < 0) error("cd: cannot change directory");
  } else if (str_eq(v[0], "ls")) {
    command_ls(argc > 1 ? v[1] : ".");
  } else if (str_eq(v[0], "cat")) {
    if (argc < 2) error("usage: cat FILE");
    else command_cat(v[1]);
  } else if (str_eq(v[0], "mkdir")) {
    if (argc < 2) error("usage: mkdir DIR");
    else if (syscall3(SYS_mkdirat, AT_FDCWD, (long)v[1], 0755) < 0)
      error("mkdir: failed");
  } else if (str_eq(v[0], "touch")) {
    if (argc < 2) error("usage: touch FILE");
    else {
      long fd = syscall6(SYS_openat, AT_FDCWD, (long)v[1],
                         O_WRONLY | O_CREAT, MODE_FILE, 0, 0);
      if (fd < 0) error("touch: failed");
      else syscall1(SYS_close, fd);
    }
  } else if (str_eq(v[0], "rm")) {
    if (argc < 2) error("usage: rm FILE");
    else if (syscall3(SYS_unlinkat, AT_FDCWD, (long)v[1], 0) < 0)
      error("rm: failed");
  } else if (str_eq(v[0], "clear")) {
    puts("\033[2J\033[H");
  } else if (str_eq(v[0], "uname")) {
    struct utsname { char field[6][65]; } u;
    if (syscall1(SYS_uname, (long)&u) < 0) error("uname: failed");
    else { puts(u.field[0]); puts(" "); puts(u.field[2]); puts("\n"); }
  } else if (str_eq(v[0], "exit")) {
    long pid = syscall1(SYS_getpid, 0);
    if (pid == 1) error("ml64sh: refusing to exit as PID 1");
    else syscall1(SYS_exit, 0);
  } else {
    puts("ml64sh: "); puts(v[0]);
    puts(": command not found (built-ins only)\n");
  }
}
__attribute__((noreturn)) void _start(void) {
  char line[LINE_MAX];
  char *argv[ARGS_MAX + 1];
  puts("\nMicroLinux 64 — minimal Linux userland\n");
  puts("Type 'help' for built-in commands.\n\n");
  for (;;) {
    prompt();
    usize used = 0;
    while (used < LINE_MAX - 1) {
      char c;
      long n = syscall3(SYS_read, 0, (long)&c, 1);
      if (n == 0) syscall1(SYS_exit, 0); /* EOF: return cleanly in test/non-interactive use. */
      if (n < 0) {
        if (used) break;
        continue;
      }
      if (c == '\n') break;
      if (c == '\b' || c == 127) {
        if (used) { --used; puts("\b \b"); }
        continue;
      }
      line[used++] = c;
      write_n(&c, 1);
    }
    puts("\n");
    line[used] = 0;
    int argc = tokenize(line, argv);
    if (argc > 0) run_command(argc, argv);
  }
}

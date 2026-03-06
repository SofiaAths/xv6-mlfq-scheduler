#define SBRK_ERROR ((char *)-1)

struct stat;

// Δομή που χρησιμοποιείται από την κλήση συστήματος getpinfo(συμβατή με kernel/syspro.c) για τη μεταφορά πληροφοριών διεργασιών από τον πυρήνα στο user space
#define NPROC 64 // Μέγιστος αριθμός διεργασιών που μπορεί να υποστηρίξει το xv6, πρέπει να ταιριάζει με τον πυρήνα. Εξασφαλίζει ότι το user struct έχει ίδιο μέγεθος με του kernel.
struct pstat {
  int pid[NPROC];      // Πίνακας με τα PID όλων των διεργασιών που επιστρέφει ο kernel
  int ppid[NPROC];     // Πίνακας με τα PID των γονικών διεργασιών
  char name[NPROC][16]; // Πίνακας με τα ονόματα των διεργασιών για εμφάνιση 
  int priority[NPROC]; // Επίπεδο προτεραιότητας MLFQ για κάθε διεργασία (0 υψηλότερη)
  int state[NPROC];    // Κατάσταση κάθε διεργασίας (RUNNING, RUNNABLE κλπ)
  uint64 sz[NPROC];    // Μέγεθος μνήμης κάθε διεργασίας σε bytes
  int inuse[NPROC];    // Flag που δείχνει αν η θέση του πίνακα αντιστοιχεί σε ενεργή διεργασία
};

// system calls
int fork(void);
int exit(int) __attribute__((noreturn));
int wait(int*);
int pipe(int*);
int write(int, const void*, int);
int read(int, void*, int);
int close(int);
int kill(int);
int exec(const char*, char**);
int open(const char*, int);
int mknod(const char*, short, short);
int unlink(const char*);
int fstat(int fd, struct stat*);
int link(const char*, const char*);
int mkdir(const char*);
int chdir(const char*);
int dup(int);
int getpid(void);
char* sys_sbrk(int,int);
int pause(int);
int uptime(void);
int getpinfo(struct pstat*); // Δήλωση της system call ώστε τα user προγράμματα να μπορούν να καλέσουν τον kernel. Επιτρέπει σε πρόγραμμα όπως το ps.c να γράψει: getpinfo(&ps); χωρίς compile error. Επιτρέπει στο user πρόγραμμα να την καλέσει.

// ulib.c
int stat(const char*, struct stat*);
char* strcpy(char*, const char*);
void *memmove(void*, const void*, int);
char* strchr(const char*, char c);
int strcmp(const char*, const char*);
char* gets(char*, int max);
uint strlen(const char*);
void* memset(void*, int, uint);
int atoi(const char*);
int memcmp(const void *, const void *, uint);
void *memcpy(void *, const void *, uint);
char* sbrk(int);
char* sbrklazy(int);

// printf.c
void fprintf(int, const char*, ...) __attribute__ ((format (printf, 2, 3)));
void printf(const char*, ...) __attribute__ ((format (printf, 1, 2)));

// umalloc.c
void* malloc(uint);
void free(void*);

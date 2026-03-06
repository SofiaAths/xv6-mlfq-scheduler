# Λειτουργικά Συστήµατα (K22) / Περίοδος 2025-2026 2η Εργασία
# MLFQ Scheduler for xv6

Όνομα: Σοφία Αθανασοπούλου AM: 1115202100283

## Περιγραφή
## Τι ακριβώς έκανα: 

Αντικατέστησα τον απλό round-robin scheduler του xv6 με έναν MLFQ scheduler που έχει 4 επίπεδα προτεραιότητας.

## Αρχεία που άλλαξα

- `kernel/proc.h` - πρόσθεσα MLFQ fields
- `kernel/proc.c` - έγραψα τον MLFQ scheduler και βοηθητικές συναρτήσεις
- `kernel/trap.c` - προσθήκη mlfq_tick() στα timer interrupts
- `kernel/defs.h` - declaration του mlfq_tick()
- `kernel/syscall.h` - πρόσθεσα SYS_getpinfo
- `kernel/syscall.c` - πρόσθεσα το getpinfo στον πίνακα
- `kernel/sysproc.c` - υλοποίηση του sys_getpinfo() με extern proc array
- `user/user.h` - struct pstat και δήλωση του getpinfo()
- `user/usys.pl` - entry για το getpinfo
- `user/ps.c` - νέο αρχείο
- `Makefile` - πρόσθεσα το ps

## Για το αρχείο kernel/proc.h: 
Πρόσθεσα στο `kernel/proc.h` αλλαγές στο struct proc:
- `priority` - επίπεδο προτεραιότητας (0-3, όπου 0 είναι η υψηλότερη)
- `ticks_used` - πόσα ticks έχει χρησιμοποιήσει
- `wait_ticks` - πόσα ticks περιμένει
- `time_slice` - το time slice για προτεραιότητα

## Για το αρχείο kernel/proc.c (Λογική MLFQ Scheduler): 
Time Slices ανά προτεραιότητα:
- Προτεραιότητα 0: 4 ticks (~40ms)
- Προτεραιότητα 1: 8 ticks (~80ms)
- Προτεραιότητα 2: 16 ticks (~160ms)
- Προτεραιότητα 3: 32 ticks (~320ms)

### Λογική του scheduler (Κανόνες)
- Ο scheduler διαλέγει πάντα τη διεργασία με την υψηλότερη προτεραιότητα. Μέσα στην ίδια προτεραιότητα χρησιμοποιεί round-robin.
- Νέες διεργασίες ξεκινάνε στην προτεραιότητα 0. Όταν ξοδεύουν το time slice τους, πέφτουν στην επόμενη χαμηλότερη προτεραιότητα.
- Με voluntary yield: διατήρηση υπόλοιπου time slice
- Priority Boost (Πρόληψη Starvation): Αν μια διεργασία περιμένει 10 φορές το time slice της τότε γίνεται boost ένα επίπεδο πάνω

Προστεθείσες Συναρτήσεις:
- `get_time_slice(int priority)` - Επιστρέφει time slice
- `set_priority(struct proc *p, int new_priority)` - Αλλάζει προτεραιότητα
- `mlfq_tick()` - Ενημερώνει counters σε κάθε timer tick

## Για το αρχείο kernel/trap.c:
Τροποποίηση `usertrap()` και `kerneltrap()`:
- Καλεί `mlfq_tick()` σε κάθε timer interrupt
- Ενημερώνει `ticks_used` για RUNNING διεργασία
- Ενημερώνει `wait_ticks` για RUNNABLE διεργασίες
- Ελέγχει για υποβιβασμό ή boost

## Για το αρχείο kernel/sysproc.c:
System call getpinfo(): Πρόσθεσα νέα system call `getpinfo(struct pstat *)` που επιστρέφει πληροφορίες για όλες τις διεργασίες (pid, ppid, όνομα, προτεραιότητα, κατάσταση, μέγεθος).

## Για το αρχείο user/user.h: 
Το struct pstat ορίζεται στο `user/user.h` και περιέχει πίνακες για όλα τα NPROC processes. Επιστρέφει πληροφορίες για όλες τις διεργασίες συμπεριλαμβανομένων των προτεραιοτήτων MLFQ.

struct pstat {
  int pid[NPROC];
  int ppid[NPROC];
  char name[NPROC][16];
  int priority[NPROC];
  int state[NPROC];
  uint64 sz[NPROC];
  int inuse[NPROC];
};

## Νέο αρχείο (user/ps.c)
Έφτιαξα το `user/ps.c` που καλεί το getpinfo() και δείχνει τις πληροφορίες των διεργασιών σε μορφή πίνακα. Στο πίνακα εμφανίζει PID, PPID, PRI (priority), STATE, SIZE, NAME.

Παράδειγμα εξόδου:
```
PID     PPID    PRI     STATE           SIZE    NAME
1       0       0       SLEEP           12288   init
2       1       0       RUN             16384   sh
```
# Αρχείο (Makefile)
Προσθήκη `$U/_ps\` στη λίστα UPROGS

## Πώς ακριβώς δουλεύει:
### MLFQ Tick Accounting
Κάθε timer tick, το `mlfq_tick()` αυξάνει τα ticks_used για τη διεργασία που τρέχει. Αν φτάσει το time slice, πέφτει προτεραιότητα.

### Επιλογή Scheduler
Ο scheduler στο `kernel/proc.c` ψάχνει από την προτεραιότητα 0 μέχρι την 3 και παίρνει την πρώτη RUNNABLE που βρίσκει. Έτσι τρέχουν πάντα πρώτα οι υψηλότερης προτεραιότητας. Όταν βάζει μια διεργασία να τρέξει, μηδενίζει το wait_ticks της. Όσες δεν επιλέγονται αυξάνουν το wait_ticks τους, και αν περιμένουν πολύ ανεβαίνουν προτεραιότητα.

### Διατήρηση Time Slice
Όταν μια διεργασία κάνει voluntary yield:
- Το `ticks_used` ΔΕΝ κάνει reset
- Συνεχίζει με το υπόλοιπο time slice
- Το `ticks_used` κάνει reset μόνο σε αλλαγή προτεραιότητας

## Compilation

```bash
make clean
make
CPUS=1 make qemu
```

Μέσα στο xv6:
```bash
$ ps
$ usertests
```
## Παράδειγμα
Όταν πατηθεί η εντολή "ps" εμφανίζεται:
 
```bash
$ ps
PID     PPID    PRI     STATE           SIZE    NAME
1       0       0       SLEEP           16384   init
2       1       0       SLEEP           20480   sh
3       2       0       RUN             16384   ps
$ 
```

Προβολή διεργασιών με προτεραιότητες

Όταν πατηθεί η εντολή "usertests" εμφανίζεται:

$ usertests
...
ALL TESTS PASSED
$

Εκτέλεση όλων των tests

## Τι θα εκτυπώσει στο τέλος (εντολή "usertests"):
Το usertests πρέπει να δείξει στο τέλος "ALL TESTS PASSED". Και μετά από κάτω θα εμφανιστεί "$". 
Χρειάζεται κάποιο χρόνο για να εμφανίσει "ALL TESTS PASSED" στο Terminal, περίπου 4-5 λεπτά, αφού δώσουμε την εντολή "usertests". 

## Περιορισμοί

- O(NPROC) overhead του scheduler (αποδεκτό για NPROC=64)
- Απλό round-robin εντός προτεραιότητας
- Καμία παρακολούθηση συνολικού CPU time
- Σταθερή granularity time slice (~10ms)


# Σχόλια:
Στα αρχεία κώδικα που έχω αλλάξει και προσθέσει πράγματα, έχω βάλει σχόλια στα ελληνικά για να φαίνεται καλύτερα. 
#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

extern struct proc proc[NPROC]; // Δηλώνει ότι ο πίνακας διεργασιών ορίζεται αλλού (proc.c) ώστε να μπορούμε να τον διαβάσουμε εδώ. Βοηθά στο να επιτρέπει στο sys_getpinfo να σαρώσει όλες τις διεργασίες του kernel. 

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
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
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if(t == SBRK_EAGER || n < 0) {
    if(growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if(addr + n < addr)
      return -1;
    if(addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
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

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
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

// Δομή μεταφοράς πληροφοριών διεργασιών προς το user space. Είναι πίνακες μεγέθους NPROC γιατί αντιστοιχούν στον πίνακα proc[NPROC] του kernel.
// Πρέπει να είναι απολύτως συμβατή με τη struct pstat στο user/user.h
struct pstat { //ΧΩΡΙΣ ΑΥΤΗ Ο ps ΔΕΝ θΑ ΕΒΛΕΠΕ ΤΙΠΟΤΑ. ΔΕΝ ΘΑ ΜΠΟΡΟΥΣΕ ΝΑ ΕΜΦΑΝΙΣΕΙ priority. 
  int pid[NPROC]; // Πίνακας με τα PIDs όλων των διεργασιών. Το PID κάθε διεργασίας αντιστοιχεί στο p->pid το χρησιμοποιεί το ps για εμφάνιση
  int ppid[NPROC]; // Πίνακας με τα parent PIDs. Δείχνει ιεραρχία διεργασιών.
  char name[NPROC][16]; // Ονόματα διεργασιών για εμφάνιση στο ps
  int priority[NPROC]; // Επίπεδο προτεραιότητας MLFQ για κάθε διεργασία, τιμές 0–3
  int state[NPROC]; // Κατάσταση διεργασίας (RUNNABLE, RUNNING κλπ)
  uint64 sz[NPROC]; // Μέγεθος μνήμης διεργασίας, από p->sz, σε bytes
  int inuse[NPROC]; // Flag που δείχνει αν το slot χρησιμοποιείται, δηλαδή 1 → υπάρχει διεργασία, 0 → κενή θέση
};

// Κλήση συστήματος getpinfo και βασικό σημείο της getpinfo 
uint64
sys_getpinfo(void) //Εδώ διαβάζει τον πίνακα proc, γεμίζει το struct pstat και κάνει copyout η getpinfo. (kernel space->user space)
{
  uint64 addr; // Θα κρατήσει τη διεύθυνση στο user space όπου θα γραφτούν τα δεδομένα
  struct pstat ps; // Τοπική δομή στον kernel που θα γεμίσουμε με πληροφορίες διεργασιών
  struct proc *p; // Δείκτης για διάσχιση του πίνακα διεργασιών proc[]
  int i; // Μετρητής θέσης μέσα στους πίνακες της pstat
  
  argaddr(0, &addr); // Διαβάζει από τα ορίσματα της syscall τη διεύθυνση του user buffer όπου θα γραφτούν τα δεδομένα. 1. Παίρνει user pointer, παίρνει πού θα γράψει τα δεδομένα.
  
  if(addr == 0)
    return -1; // Έλεγχος για άκυρη (NULL) διεύθυνση από το user space
  
  
  for(i = 0; i < NPROC; i++) {
    ps.inuse[i] = 0; // Αρχικοποίηση: θεωρούμε αρχικά ότι καμία θέση διεργασίας δεν χρησιμοποιείται. Αποφεύγει σκουπίδια στο output.
  }
  
  // Συλλογή πληροφοριών για κάθε διεργασία
  i = 0;
  for(p = proc; p < &proc[NPROC]; p++) { // 2. Σαρώνει τον πίνακα διεργασιών. Διαβάζει όλες τις διεργασίες.
    acquire(&p->lock); // Κλειδώνει τη διεργασία για ασφαλή ανάγνωση των πεδίων της
    
    if(p->state != UNUSED) {
      ps.inuse[i] = 1; // Σηματοδοτεί ότι η συγκεκριμένη θέση του πίνακα αντιστοιχεί σε ενεργή διεργασία. Χρήσιμο για το user ps.
      // 3. Γεμίζει τη struct pstat
      ps.pid[i] = p->pid;  // Αντιγράφει το PID της διεργασίας
      ps.priority[i] = p->priority; // Αντιγράφει το επίπεδο προτεραιότητας MLFQ
      ps.state[i] = p->state; // Αντιγράφει την τρέχουσα κατάσταση διεργασίας
      ps.sz[i] = p->sz;  // Αντιγράφει το μέγεθος μνήμης της διεργασίας
      
      if(p->parent) {
        ps.ppid[i] = p->parent->pid; // Αν υπάρχει γονική διεργασία, αποθηκεύει το PID της
      } else {
        ps.ppid[i] = 0; // Αλλιώς θέτει 0 (π.χ. για init)
      }
      
      safestrcpy(ps.name[i], p->name, 16); // Αντιγράφει με ασφάλεια το όνομα της διεργασίας στο buffer εξόδου. Αποφεύγει overflow.
    }
    
    release(&p->lock); // Απελευθερώνει το lock της διεργασίας μετά την ανάγνωση των δεδομένων
    i++;
  }
  
    // Αντιγραφή της δομής pstat από τον πυρήνα στο user space
  if(copyout(myproc()->pagetable, addr, (char *)&ps, sizeof(ps)) < 0) // 4. Αντιγράφει στο user space. Χωρίς αυτό το user δεν βλέπει τίποτα. ΓΡΑΜΜΗ ΚΛΕΙΔΙ για μεταφορά πληροφοριών kernel space σε user space. 
    return -1; // Μεταφέρει τη συμπληρωμένη δομή pstat από kernel σε user space με ασφάλεια. Επιστρέφει -1 σε περίπτωση σφάλματος αντιγραφής. Εδώ γίνεται kernel → user. Χωρίς αυτό το ps δεν θα έβλεπε δεδομένα.

  
  return 0; // Επιτυχής ολοκλήρωση της system call getpinfo. 5. Επιστρέφει επιτυχία
}

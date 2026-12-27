/* killanyone: what the three parts (weapons, cover, movement) share. Defined in killanyone.c. */
#define KILLANYONE 1
extern void ka_log(int part, const char *s);          /* whole lines go to killanyone.log, marked with the part */
extern int ka_standalone(int part);                   /* 1 = the separate mod of this part is installed too: this part stays off */
extern void ka_lock(void), ka_unlock(void);           /* one writer of game code at a time (two parts change code on the same page) */
enum { KA_WEAPONS, KA_COVER, KA_MOVEMENT, KA_MAIN };

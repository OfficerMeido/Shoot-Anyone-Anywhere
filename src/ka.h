/* killanyone: what the four parts (weapons, cover, movement, scenes) share. Defined in killanyone.c. */
#define KILLANYONE 1
extern void ka_log(int part, const char *s);          /* whole lines go to killanyone.log, marked with the part */
extern int ka_standalone(int part);                   /* 1 = the separate mod of this part is installed too: this part stays off */
extern void ka_lock(void), ka_unlock(void);           /* one writer of game code at a time (two parts change code on the same page) */
/* Somebody from a scene the player character talks to or fights with: for the weapons part he then counts as 'the partner' (partner.h: he answers a taunt, the
   button says 'provoke' after it, he fights). ka_foe = him (0 = nobody), ka_foe_at = last seen to (ms); ka_fight = number of somebody who shall fight now. */
extern volatile unsigned long long ka_foe; extern volatile unsigned ka_foe_at, ka_fight;
enum { KA_WEAPONS, KA_COVER, KA_MOVEMENT, KA_SCENES, KA_MAIN };

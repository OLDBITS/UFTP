/*--- EXAMPLE.C -------------------------------------------------------------*/
/* Example program for the blink subroutine */
/* The MSX Maniac (pd) June 1993 */

#include <stdio.h>
#include <glib.h>


VOID Blink();					/* Header definition */


#define 	BL_ON		((char) 0xFF)
#define 	BL_OFF		((char) 0x00)

#define 	WIDTH		80


int  pos;

VOID main() {
   filvrm(0x800, 240, (char) 0);		/* Reset blinks */
   wrtvdp((char) 13, 0xF0);			/* Blinks on */
   wrtvdp((char) 12, 0xA6);			/* Blink color numbers */

   for (pos = 0; pos < 1920; pos += WIDTH + 2)	/* Art with a capital A */
      Blink(BL_ON, pos, pos + 32);
   for (pos = 24; pos < 1920; pos += WIDTH + 1)
      Blink(BL_OFF, pos, pos + 7);

   getch();
   wrtvdp((char) 13, 0x22);			/* Blinking blinks.. */

   getch();
   filvrm(0x800, 240, (char) 0);		/* Reset blinks */
}

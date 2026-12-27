/* nlasrvdt: the program the 315-6149 I/O controller runs. It is Sega's binary (Mioz 1.102000), which
   tools/doa2rom.py cuts from the ROM into build/orig; libam sends it at the start. */
#include "nlam.h"

char nla6149Program[] = {
#include "nla6149.h"
};
char nla6149ProgramEnd[] = { 0 };

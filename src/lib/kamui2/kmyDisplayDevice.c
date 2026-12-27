/* kmyDisplayDevice: the display device, its state, and the frame buffers' handles. */
#include "kmy.h"

volatile KMY_DEVICE kmyDisplayDevice;
volatile KMYDISPLAY kmyDisplayExtension;
volatile KMYFRAMEBUFFER kmyFBAttrib[KMY_MAX_FRAMEBUFFER];

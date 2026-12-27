/* kmiglobal: the state of Kamui2's upper layer and of its flow control. */
#include "kmy.h"
#include "kmi.h"

KMI_STATE kmiExtension;
volatile KMIFLOWCTRL kmiFlowCTRLExtension;
KMIFLOWCTRL * volatile kmiFlowCTRLObject = NULL;

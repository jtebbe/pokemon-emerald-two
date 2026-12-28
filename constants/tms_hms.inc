#ifndef GUARD_CONSTANTS_TMS_HMS_INC
#define GUARD_CONSTANTS_TMS_HMS_INC

#include "constants/items.h"
#include "constants/tms_hms.h"

@ Match enum TMHMItemId in include/item.h. The HMs and other items
@ occupy the gap between TM231 and TM232.
	.macro enum_tm name:req
	.if __enum__ == ITEM_TM231 + 1
	enum_start ITEM_TM232
	.endif
	enum \name
	.endm

#define EQUIV_TM(id) enum_tm ITEM_TM_ ## id;
#define EQUIV_HM(id) enum ITEM_HM_ ## id;
	enum_start ITEM_TM01
FOREACH_TM(EQUIV_TM)
	.purgem enum_tm
	enum_start ITEM_HM01
FOREACH_HM(EQUIV_HM)
#undef EQUIV_TM
#undef EQUIV_HM

#endif @ GUARD_CONSTANTS_TMS_HMS_INC

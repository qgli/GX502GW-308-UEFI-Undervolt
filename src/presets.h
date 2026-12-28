/* Core and ring use the same signed 11-bit offset in 1/1024 V steps.
   No voltage override, ratio changes or arbitrary input. */
enum { CORE=0, RING=2, CAPS=1, QUERY=0x10, APPLY=0x11 };
#include "values.h"
static int is_target(UINT32 v){return v==SLOT_1 || v==SLOT_2 || v==SLOT_3;}
static UINT32 preset_for(unsigned key){
    switch(key){
    case '1':return SLOT_1;
    case '2':return SLOT_2;
    case '3':return SLOT_3;
    default:return 0;
    }
}

/** (C) 27 of September, 2025 Burt Sumner */
/** Free to use, but this copyright message must remain here */

#ifndef _KEY_STATUS_
#define _KEY_STATUS_

#include <GBAdev_memmap.h>
#include <GBAdev_functions.h>
#include <GBAdev_types.h>
#include <GBAdev_memdef.h>
#ifdef __cplusplus
extern "C" {
#endif  /* C++ Name mangler guard */

extern u16 KEY_CURR, KEY_PREV;

//#define KEY_PRESSED(key) (KEY_##key&KEY_CURR)
//#define KEY_STROKE(key)  ((KEY_##key&KEY_CURR) && !(KEY_##key&KEY_PREV))

void Chess_Engine_SetupKeySync(u16 keys);


u16 Key_Poll(void);

INLINE u16 Key_Sync(u16 continuous_keys, u16 discrete_keys) {
  continuous_keys |= discrete_keys;
  while (!(Key_Poll()&continuous_keys)) continue;
  continuous_keys &= KEY_CURR;
  if (continuous_keys&discrete_keys) {
    while (!(REG_KEY_STAT&continuous_keys)) SUPERVISOR_CALL(0x05);
  }
  return continuous_keys;
}

INLINE u16 Key_Sync_Continuous(u16 keys) {
  while (!(Key_Poll()&keys)) continue;
  return KEY_CURR&keys;
}

INLINE u16 Key_Sync_Discrete(u16 keys) {
  u16 ret;
  while (ret=Key_Poll()&keys, !ret) continue;
  while (Key_Poll()&keys) continue;
  return ret;
}



#ifdef __cplusplus
}
#endif  /* C++ Name mangler guard */

#endif  /* _KEY_STATUS_ */

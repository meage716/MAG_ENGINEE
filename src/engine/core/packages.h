#ifndef MAG_PACKAGES_H
#define MAG_PACKAGES_H
#include "../mag_types.h"
void MagResetPackages(int width, int height);
void MagBeginPackages(void);
void MagEndPackages(f32 dt);
u32 MagBackground(void);
bool MagTakeRestart(void);
#endif

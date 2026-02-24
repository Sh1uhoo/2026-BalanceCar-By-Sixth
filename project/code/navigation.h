#ifndef NAVIGATION_H_
#define NAVIGATION_H_
#include "display/oled_vecmath.h"

typedef struct {
  float ki, kp;
  float clamp;
  vec3f error_int;
  quatf q;
  vec3f vel, pos;
} NAV_PoseInfo;

#define MAX_RECORD_POINT 1360
typedef struct {
  vec3f points[MAX_RECORD_POINT];
  int current_num;
} NAV_PathRecord;

void NAV_PathInit(NAV_PathRecord *self);
void NAV_PathInsert(NAV_PathRecord *self, vec3f new_point);
void NAV_PathSqueeze(NAV_PathRecord *self, int k);
void NAV_SavePath(NAV_PathRecord *self);
void NAV_LoadPath(NAV_PathRecord *self);

#endif // !NAVIGATION_H_

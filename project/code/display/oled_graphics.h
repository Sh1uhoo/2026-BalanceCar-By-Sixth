#ifndef __BLE_OLED_GRAPHICS_H
#define __BLE_OLED_GRAPHICS_H
#include "oled_config.h"
#include "oled_vecmath.h"

void OLED_GRAP_SetPixel(int x, int y);
void OLED_GRAP_ClearScreen(void);
void OLED_GRAP_Put(void);
void OLED_GRAP_DrawLine(int x0, int y0, int xe, int ye);
void OLED_GRAP_DrawTriangle(vec2i p[3]);

// 画折线图，自动寻找合适的比例
void OLED_GRAP_DrawLineGroup(vec2i box[2], float bound, vec2f ps[],
                             int num);
// 使用ps的x,y分量画折线图
void OLED_GRAP_DrawLineGroup2(vec2i box[2], float bound, vec3f ps[], int num);

#endif // !__BLE_OLED_GRAPHICS_H

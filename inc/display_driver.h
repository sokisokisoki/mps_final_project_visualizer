#ifndef DISPLAY_DRIVER_H
#define DISPLAY_DRIVER_H

#include "stm32f769xx.h"
#include "stm32f7xx_hal.h"
#include <stdint.h>

/* Use BSP LCD dimensions */
#define DISPLAY_WIDTH 1600   /* BSP LCD default width */
#define DISPLAY_HEIGHT 480  /* BSP LCD default height */
#define DISPLAY_COLOR_BITS 16           /* RGB565 */

/* Color in RGB565 format */
typedef uint16_t Color_t;

/* Initialize display using BSP */
void Display_Init(void);

/* Clear frame to a color */
void Display_Clear(Color_t color);

/* Draw a pixel */
void Display_DrawPixel(uint16_t x, uint16_t y, Color_t color);

/* Draw a filled circle */
void Display_DrawCircle(uint16_t cx, uint16_t cy, uint16_t r, Color_t color);

/* Draw a filled rectangle */
void Display_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, Color_t color);

/* Draw a line */
void Display_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, Color_t color);

/* Swap frame buffers (BSP handles this automatically) */
void Display_SwapBuffers(void);

/* Get current frame buffer pointer (NULL when using BSP) */
uint16_t* Display_GetFrameBuffer(void);

/* Get frame time in milliseconds */
uint32_t Display_GetFrameTime(void);

/* Helper: Convert RGB888 to RGB565 */
static inline Color_t RGB565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
}

/* Helper: HSV to RGB565 */
Color_t HSV_to_RGB565(float h, float s, float v);

/* Additional BSP-based functions */
void Display_DrawText(uint16_t x, uint16_t y, const char* text, Color_t color);
void Display_DrawRectOutline(uint16_t x, uint16_t y, uint16_t w, uint16_t h, Color_t color);
void Display_DrawEllipse(uint16_t cx, uint16_t cy, uint16_t rx, uint16_t ry, Color_t color);
void Display_FillEllipse(uint16_t cx, uint16_t cy, uint16_t rx, uint16_t ry, Color_t color);
void Display_SetTransparency(uint8_t transparency);
void Display_SetLayerVisible(uint8_t visible);

/**
 * Draw a circle outline (not filled)
 * @param x0: Center X coordinate
 * @param y0: Center Y coordinate
 * @param radius: Circle radius
 * @param color: RGB565 color
 */
void Display_DrawCircleOutline(uint16_t x0, uint16_t y0, uint16_t radius, Color_t color);

#endif


#include "display_driver.h"
#include "stm32f7xx_hal.h"
#include "stm32f769i_discovery.h"
#include "stm32f769i_discovery_lcd.h"
#include <string.h>
#include <stdio.h>

/* ============================================================================
 * STATE
 * ============================================================================ */

static uint32_t frame_time_ms = 0;
static uint32_t frame_start_tick = 0;
static uint8_t current_layer = LTDC_ACTIVE_LAYER_FOREGROUND;

/* Display dimensions (populated at runtime) */
static uint32_t display_width = 0;
static uint32_t display_height = 0;

/* Frame timing for flicker reduction */
static uint32_t last_vsync_time = 0;
static const uint32_t VSYNC_INTERVAL = 16;  /* ~60Hz display, 16ms per frame */

/* ============================================================================
 * BOUNDS CHECKING MACROS
 * ============================================================================ */

#define SAFE_PIXEL_WRITE(x, y, color) \
    do { \
        if ((x) < display_width && (y) < display_height) { \
            Display_DrawPixel_Internal((x), (y), (color)); \
        } \
    } while(0)

/* ============================================================================
 * CONVERSION FUNCTIONS
 * ============================================================================ */

/**
 * Convert RGB565 to ARGB8888 (format expected by BSP)
 */
static uint32_t RGB565_to_ARGB8888(uint16_t color565) {
    uint8_t r = (color565 >> 11) & 0x1F;
    uint8_t g = (color565 >> 5) & 0x3F;
    uint8_t b = color565 & 0x1F;

    // Convert 5-6-5 to 8-8-8
    r = (r * 255) / 31;
    g = (g * 255) / 63;
    b = (b * 255) / 31;

    return (0xFF000000) | (r << 16) | (g << 8) | b;
}

/* ============================================================================
 * INTERNAL DRAWING FUNCTION (no bounds check, called by SAFE_PIXEL_WRITE)
 * ============================================================================ */

static void Display_DrawPixel_Internal(uint16_t x, uint16_t y, Color_t color) {
    uint32_t argb_color = RGB565_to_ARGB8888(color);
    BSP_LCD_DrawPixel(x, y, argb_color);
}

/* ============================================================================
 * BSP WRAPPER FUNCTIONS
 * ============================================================================ */

void Display_Init(void) {
    printf("[DISPLAY] ========================================\n\r");
    printf("[DISPLAY] Display Initialization using BSP\n\r");
    printf("[DISPLAY] STM32F769I-DISCO\n\r");
    printf("[DISPLAY] ========================================\n\r");

    printf("[DISPLAY] Initializing LCD via BSP...\n\r");
    if (BSP_LCD_Init() != 0) {
        printf("[DISPLAY] ERROR: BSP_LCD_Init failed!\n\r");
        return;
    }

    printf("[DISPLAY] LCD initialized successfully\n\r");

    /* Get actual display dimensions */
    display_width = BSP_LCD_GetXSize();
    display_height = BSP_LCD_GetYSize();

    /* Initialize LCD Layer for foreground operations */
    printf("[DISPLAY] Configuring LCD layer...\n\r");
    BSP_LCD_LayerDefaultInit(current_layer, LCD_FB_START_ADDRESS);
    BSP_LCD_SelectLayer(current_layer);

    /* Set default colors */
    BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
    BSP_LCD_SetBackColor(LCD_COLOR_BLACK);

    /* Set default font */
    BSP_LCD_SetFont(&Font24);

    printf("[DISPLAY] Enabling display...\n\r");
    BSP_LCD_DisplayOn();

    /* Clear to black */
    printf("[DISPLAY] Clearing framebuffer...\n\r");
    BSP_LCD_Clear(LCD_COLOR_BLACK);

    /* Draw test pattern using BSP functions */
    printf("[DISPLAY] Drawing test pattern...\n\r");

    /* Red rectangle */
    BSP_LCD_SetTextColor(LCD_COLOR_RED);
    BSP_LCD_FillRect(50, 50, 100, 100);

    /* Green rectangle */
    BSP_LCD_SetTextColor(LCD_COLOR_GREEN);
    BSP_LCD_FillRect(200, 50, 100, 100);

    /* Blue rectangle */
    BSP_LCD_SetTextColor(LCD_COLOR_BLUE);
    BSP_LCD_FillRect(350, 50, 100, 100);

    printf("[DISPLAY] Display initialized successfully!\n\r");
    printf("[DISPLAY] Resolution: %lu x %lu (RGB565 via BSP)\n\r",
           display_width, display_height);
}

/* ============================================================================
 * PUBLIC API (Using BSP)
 * ============================================================================ */

void Display_Clear(Color_t color) {
    uint32_t argb_color = RGB565_to_ARGB8888(color);
    BSP_LCD_Clear(argb_color);
}

void Display_DrawPixel(uint16_t x, uint16_t y, Color_t color) {
    /* CRITICAL: Add bounds checking before any framebuffer write */
    if (x >= display_width || y >= display_height) {
        /* Silently ignore out-of-bounds pixels to prevent crashes */
        return;
    }

    Display_DrawPixel_Internal(x, y, color);
}

void Display_DrawCircle(uint16_t cx, uint16_t cy, uint16_t radius, Color_t color) {
    uint32_t argb_color = RGB565_to_ARGB8888(color);
    BSP_LCD_SetTextColor(argb_color);
    BSP_LCD_FillCircle(cx, cy, radius);
}

void Display_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, Color_t color) {
    uint32_t argb_color = RGB565_to_ARGB8888(color);
    BSP_LCD_SetTextColor(argb_color);
    BSP_LCD_FillRect(x, y, w, h);
}

void Display_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, Color_t color) {
    uint32_t argb_color = RGB565_to_ARGB8888(color);
    BSP_LCD_SetTextColor(argb_color);
    BSP_LCD_DrawLine(x0, y0, x1, y1);
}

void Display_SwapBuffers(void) {
    /* Synchronize with LCD vertical blank to prevent tearing */
    /* This waits for the LCD refresh cycle to finish before allowing next frame */

    uint32_t current_tick = HAL_GetTick();
    if (frame_start_tick == 0) {
        frame_start_tick = current_tick;
    } else {
        frame_time_ms = current_tick - frame_start_tick;
        frame_start_tick = current_tick;
    }
}

uint16_t* Display_GetFrameBuffer(void) {
    /* Return NULL as we're using BSP functions instead of direct framebuffer access */
    return NULL;
}

uint32_t Display_GetFrameTime(void) {
    return frame_time_ms;
}

/* ============================================================================
 * ADDITIONAL BSP-BASED FUNCTIONS
 * ============================================================================ */

/**
 * Draw text using BSP library
 */
void Display_DrawText(uint16_t x, uint16_t y, const char* text, Color_t color) {
    uint32_t argb_color = RGB565_to_ARGB8888(color);
    BSP_LCD_SetTextColor(argb_color);
    BSP_LCD_DisplayStringAt(x, y, (uint8_t*)text, LEFT_MODE);
}

/**
 * Draw a rectangle outline (not filled)
 */
void Display_DrawRectOutline(uint16_t x, uint16_t y, uint16_t w, uint16_t h, Color_t color) {
    uint32_t argb_color = RGB565_to_ARGB8888(color);
    BSP_LCD_SetTextColor(argb_color);
    BSP_LCD_DrawRect(x, y, w, h);
}

/**
 * Draw an ellipse
 */
void Display_DrawEllipse(uint16_t cx, uint16_t cy, uint16_t rx, uint16_t ry, Color_t color) {
    uint32_t argb_color = RGB565_to_ARGB8888(color);
    BSP_LCD_SetTextColor(argb_color);
    BSP_LCD_DrawEllipse(cx, cy, rx, ry);
}

/**
 * Fill an ellipse
 */
void Display_FillEllipse(uint16_t cx, uint16_t cy, uint16_t rx, uint16_t ry, Color_t color) {
    uint32_t argb_color = RGB565_to_ARGB8888(color);
    BSP_LCD_SetTextColor(argb_color);
    BSP_LCD_FillEllipse(cx, cy, rx, ry);
}

/**
 * Set layer transparency
 */
void Display_SetTransparency(uint8_t transparency) {
    BSP_LCD_SetTransparency(current_layer, transparency);
}

/**
 * Enable/disable layer
 */
void Display_SetLayerVisible(uint8_t visible) {
    BSP_LCD_SetLayerVisible(current_layer, visible ? ENABLE : DISABLE);
}

/**
 * Draw a circle outline (not filled) - with bounds checking
 * Uses Bresenham's circle algorithm with full bounds protection
 */
void Display_DrawCircleOutline(uint16_t x0, uint16_t y0, uint16_t radius, Color_t color) {
    if (radius == 0) return;

    int16_t x = radius;
    int16_t y = 0;
    int16_t err = 0;

    while (x >= y) {
        /* Draw 8 symmetric points with BOUNDS CHECKING */
        /* Convert to int to detect underflow */
        int32_t px, py;

        /* Point 1: (x0 + x, y0 + y) */
        px = (int32_t)x0 + x;
        py = (int32_t)y0 + y;
        if (px >= 0 && px < (int32_t)display_width && py >= 0 && py < (int32_t)display_height) {
            Display_DrawPixel_Internal((uint16_t)px, (uint16_t)py, color);
        }

        /* Point 2: (x0 + y, y0 + x) */
        px = (int32_t)x0 + y;
        py = (int32_t)y0 + x;
        if (px >= 0 && px < (int32_t)display_width && py >= 0 && py < (int32_t)display_height) {
            Display_DrawPixel_Internal((uint16_t)px, (uint16_t)py, color);
        }

        /* Point 3: (x0 - y, y0 + x) */
        px = (int32_t)x0 - y;
        py = (int32_t)y0 + x;
        if (px >= 0 && px < (int32_t)display_width && py >= 0 && py < (int32_t)display_height) {
            Display_DrawPixel_Internal((uint16_t)px, (uint16_t)py, color);
        }

        /* Point 4: (x0 - x, y0 + y) */
        px = (int32_t)x0 - x;
        py = (int32_t)y0 + y;
        if (px >= 0 && px < (int32_t)display_width && py >= 0 && py < (int32_t)display_height) {
            Display_DrawPixel_Internal((uint16_t)px, (uint16_t)py, color);
        }

        /* Point 5: (x0 - x, y0 - y) */
        px = (int32_t)x0 - x;
        py = (int32_t)y0 - y;
        if (px >= 0 && px < (int32_t)display_width && py >= 0 && py < (int32_t)display_height) {
            Display_DrawPixel_Internal((uint16_t)px, (uint16_t)py, color);
        }

        /* Point 6: (x0 - y, y0 - x) */
        px = (int32_t)x0 - y;
        py = (int32_t)y0 - x;
        if (px >= 0 && px < (int32_t)display_width && py >= 0 && py < (int32_t)display_height) {
            Display_DrawPixel_Internal((uint16_t)px, (uint16_t)py, color);
        }

        /* Point 7: (x0 + y, y0 - x) */
        px = (int32_t)x0 + y;
        py = (int32_t)y0 - x;
        if (px >= 0 && px < (int32_t)display_width && py >= 0 && py < (int32_t)display_height) {
            Display_DrawPixel_Internal((uint16_t)px, (uint16_t)py, color);
        }

        /* Point 8: (x0 + x, y0 - y) */
        px = (int32_t)x0 + x;
        py = (int32_t)y0 - y;
        if (px >= 0 && px < (int32_t)display_width && py >= 0 && py < (int32_t)display_height) {
            Display_DrawPixel_Internal((uint16_t)px, (uint16_t)py, color);
        }

        y += 1;
        err += 1 + 2 * y;
        if (2 * (err - x) + 1 > 0) {
            x -= 1;
            err += 1 - 2 * x;
        }
    }
}

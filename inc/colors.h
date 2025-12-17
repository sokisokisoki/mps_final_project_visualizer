#ifndef COLORS_H
#define COLORS_H

#include <stdint.h>

/* ============================================================================
 * COLOR DEFINITIONS (RGB565)
 * ============================================================================ */

/* Basic Colors */
#define COLOR_BLACK         0x0000
#define COLOR_WHITE         0xFFFF
#define COLOR_RED           0xF800
#define COLOR_GREEN         0x07E0
#define COLOR_BLUE          0x001F
#define COLOR_CYAN          0x07FF
#define COLOR_MAGENTA       0xF81F
#define COLOR_YELLOW        0xFFE0

/* Dark Colors */
#define COLOR_DARK_RED      0x7800
#define COLOR_DARK_GREEN    0x0400
#define COLOR_DARK_BLUE     0x0010

/* Grays */
#define COLOR_GRAY          0x8410
#define COLOR_LIGHT_GRAY    0xC618
#define COLOR_DARK_GRAY     0x4208

/* ============================================================================
 * PALETTE DEFINITIONS
 * ============================================================================ */

#define PALETTE_VIBRANCY_SIZE 7
#define PALETTE_COOL_SIZE 5
#define PALETTE_WARM_SIZE 4

extern const uint16_t PALETTE_VIBRANCY[PALETTE_VIBRANCY_SIZE];
extern const uint16_t PALETTE_COOL[PALETTE_COOL_SIZE];
extern const uint16_t PALETTE_WARM[PALETTE_WARM_SIZE];

/* ============================================================================
 * PUBLIC API
 * ============================================================================ */

/**
 * Convert 8-bit RGB (0-255) to RGB565 (16-bit)
 *
 * RGB565 format: RRRRR GGG GGG BBBBB
 *   - Red:   5 bits (bits 15-11)
 *   - Green: 6 bits (bits 10-5)
 *   - Blue:  5 bits (bits 4-0)
 */
uint16_t RGB565(uint8_t r, uint8_t g, uint8_t b);

/**
 * Extract red channel from RGB565
 * Returns 8-bit value (0-255)
 */
uint8_t RGB565_GetRed(uint16_t color);

/**
 * Extract green channel from RGB565
 * Returns 8-bit value (0-255)
 */
uint8_t RGB565_GetGreen(uint16_t color);

/**
 * Extract blue channel from RGB565
 * Returns 8-bit value (0-255)
 */
uint8_t RGB565_GetBlue(uint16_t color);

/**
 * Convert HSV to RGB565
 *
 * @param h: Hue (0.0 - 1.0, where 0=red, 0.33=green, 0.66=blue, 1.0=red)
 * @param s: Saturation (0.0 = gray, 1.0 = full color)
 * @param v: Value/Brightness (0.0 = black, 1.0 = full brightness)
 * @return RGB565 color (16-bit)
 *
 * Perfect for audio-driven color mapping:
 * - Map spectral_centroid (0-1) to Hue for frequency-based color shifts
 * - Map energy (0-1) to Saturation or Value for brightness/intensity
 */
uint16_t HSV_to_RGB565(float h, float s, float v);

/**
 * Linear interpolation between two RGB565 colors
 *
 * @param color1: Start color
 * @param color2: End color
 * @param t: Interpolation factor (0.0 = color1, 1.0 = color2)
 * @return Interpolated RGB565 color
 */
uint16_t RGB565_Lerp(uint16_t color1, uint16_t color2, float t);

/**
 * Get color from palette by normalized index (0.0 - 1.0)
 *
 * @param palette: Pointer to color array
 * @param palette_size: Number of colors in palette
 * @param index: Normalized index (0.0 - 1.0)
 * @return Interpolated color from palette
 *
 * Example:
 *   float energy = features->energy[2];  // 0.0 - 1.0
 *   uint16_t color = Palette_GetColor(PALETTE_WARM, PALETTE_WARM_SIZE, energy);
 */
uint16_t Palette_GetColor(const uint16_t *palette,
                          uint32_t palette_size,
                          float index);

/**
 * Map spectral centroid (frequency brightness) to color
 * Low frequencies = warm (red), High frequencies = cool (blue)
 *
 * @param centroid: Spectral centroid value (0.0 - 1.0)
 * @return RGB565 color
 *
 * Usage: color = Color_FromSpectralCentroid(features->spectral_centroid);
 */
uint16_t Color_FromSpectralCentroid(float centroid);

/**
 * Map energy level to color saturation/brightness
 * Low energy = desaturated gray, High energy = saturated color
 *
 * @param hue: Base hue (0.0 - 1.0)
 * @param energy: Energy level (0.0 - 1.0)
 * @return RGB565 color
 *
 * Usage: color = Color_FromEnergy(0.5f, features->energy[2]);
 */
uint16_t Color_FromEnergy(float hue, float energy);

/**
 * Create a dynamic hue based on time for cycling colors
 *
 * @param tick: Current tick count
 * @param period: Period in ticks (affects rotation speed)
 * @return Normalized hue value (0.0 - 1.0)
 *
 * Usage in visualizer:
 *   static uint32_t tick = 0;
 *   float hue = Color_CyclicHue(tick++, 100);  // Period = 100 ticks
 *   uint16_t color = HSV_to_RGB565(hue, 1.0f, 1.0f);
 */
float Color_CyclicHue(uint32_t tick, uint32_t period);

#endif /* COLORS_H */

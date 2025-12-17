#include "colors.h"
#include <math.h>

/* ============================================================================
 * PALETTE DEFINITIONS
 * ============================================================================ */

/**
 * Palette: Vibrancy (high-energy colors)
 * Great for bass/energy visualization
 */
const uint16_t PALETTE_VIBRANCY[PALETTE_VIBRANCY_SIZE] = {
    0xF800,     // Red
    0xFC00,     // Orange (255, 127, 0)
    0xFFE0,     // Yellow
    0x07E0,     // Green
    0x07FF,     // Cyan
    0x001F,     // Blue
    0xF81F,     // Magenta
};

/**
 * Palette: Cool (blues and purples)
 * Great for treble/detail visualization
 */
const uint16_t PALETTE_COOL[PALETTE_COOL_SIZE] = {
    0x001F,     // Blue
    0x641F,     // Light Blue
    0x9810,     // Purple
    0xC81C,     // Magenta
    0x87FF,     // Cyan
};

/**
 * Palette: Warm (reds, oranges, yellows)
 * Great for bass/warm frequencies
 */
const uint16_t PALETTE_WARM[PALETTE_WARM_SIZE] = {
    0xF800,     // Red
    0xFC00,     // Orange-Red
    0xFE00,     // Orange
    0xFFE0,     // Yellow
};

/* ============================================================================
 * CONVERSION FUNCTIONS
 * ============================================================================ */

uint16_t RGB565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
}

uint8_t RGB565_GetRed(uint16_t color) {
    return (color >> 11) << 3;
}

uint8_t RGB565_GetGreen(uint16_t color) {
    return ((color >> 5) & 0x3F) << 2;
}

uint8_t RGB565_GetBlue(uint16_t color) {
    return (color & 0x1F) << 3;
}

/* ============================================================================
 * HSV TO RGB CONVERSION
 * ============================================================================ */

uint16_t HSV_to_RGB565(float h, float s, float v) {
    float c = v * s;
    float x = c * (1.0f - fabsf(fmodf(h * 6.0f, 2.0f) - 1.0f));
    float m = v - c;

    float r = 0.0f, g = 0.0f, b = 0.0f;

    if (h < 1.0f / 6.0f) {
        r = c;
        g = x;
        b = 0.0f;
    } else if (h < 2.0f / 6.0f) {
        r = x;
        g = c;
        b = 0.0f;
    } else if (h < 3.0f / 6.0f) {
        r = 0.0f;
        g = c;
        b = x;
    } else if (h < 4.0f / 6.0f) {
        r = 0.0f;
        g = x;
        b = c;
    } else if (h < 5.0f / 6.0f) {
        r = x;
        g = 0.0f;
        b = c;
    } else {
        r = c;
        g = 0.0f;
        b = x;
    }

    uint8_t r8 = (uint8_t)((r + m) * 255.0f);
    uint8_t g8 = (uint8_t)((g + m) * 255.0f);
    uint8_t b8 = (uint8_t)((b + m) * 255.0f);

    return RGB565(r8, g8, b8);
}

/* ============================================================================
 * COLOR INTERPOLATION
 * ============================================================================ */

uint16_t RGB565_Lerp(uint16_t color1, uint16_t color2, float t) {
    uint8_t r1 = RGB565_GetRed(color1);
    uint8_t g1 = RGB565_GetGreen(color1);
    uint8_t b1 = RGB565_GetBlue(color1);

    uint8_t r2 = RGB565_GetRed(color2);
    uint8_t g2 = RGB565_GetGreen(color2);
    uint8_t b2 = RGB565_GetBlue(color2);

    uint8_t r = (uint8_t)(r1 * (1.0f - t) + r2 * t);
    uint8_t g = (uint8_t)(g1 * (1.0f - t) + g2 * t);
    uint8_t b = (uint8_t)(b1 * (1.0f - t) + b2 * t);

    return RGB565(r, g, b);
}

/* ============================================================================
 * PALETTE FUNCTIONS
 * ============================================================================ */

uint16_t Palette_GetColor(const uint16_t *palette,
                          uint32_t palette_size,
                          float index) {
    if (palette_size == 0) {
        return COLOR_BLACK;
    }

    /* Clamp index to [0, 1] */
    if (index < 0.0f) {
        index = 0.0f;
    }
    if (index > 1.0f) {
        index = 1.0f;
    }

    /* Map to palette range */
    float scaled = index * (palette_size - 1);
    uint32_t lower = (uint32_t)scaled;
    uint32_t upper = lower + 1;
    float frac = scaled - lower;

    if (upper >= palette_size) {
        return palette[lower];
    }

    return RGB565_Lerp(palette[lower], palette[upper], frac);
}

/* ============================================================================
 * AUDIO-DRIVEN COLOR MAPPINGS
 * ============================================================================ */

uint16_t Color_FromSpectralCentroid(float centroid) {
    /* 0.0 (dark/bass) → Red
       0.5 (mid) → Yellow
       1.0 (bright/treble) → Blue */
    if (centroid < 0.5f) {
        /* Red to Yellow */
        return RGB565_Lerp(COLOR_RED, COLOR_YELLOW, centroid * 2.0f);
    } else {
        /* Yellow to Blue */
        return RGB565_Lerp(COLOR_YELLOW, COLOR_BLUE, (centroid - 0.5f) * 2.0f);
    }
}

uint16_t Color_FromEnergy(float hue, float energy) {
    /* Use HSV: hue is fixed, saturation and value driven by energy */
    return HSV_to_RGB565(hue, energy, 0.5f + energy * 0.5f);
}

float Color_CyclicHue(uint32_t tick, uint32_t period) {
    if (period == 0) {
        return 0.0f;
    }
    return (float)(tick % period) / (float)period;
}

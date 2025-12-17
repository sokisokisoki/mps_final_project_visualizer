#include "visualizer.h"
#include "colors.h"
#include "particle_system.h"
#include "stm32f769i_discovery_lcd.h"
#include <stdio.h>
#include <math.h>
#include <stdlib.h>

/* ============================================================================
 * CIRCULAR RIPPLE VISUALIZATION (FIXED & ROBUST)
 * ============================================================================ */

#ifndef PI
#define PI 3.14159265358979f
#endif

#define CIRCLE_PATH_RADIUS 180
#define DISPLAY_WIDTH 800
#define DISPLAY_HEIGHT 480
#define CIRCLE_CENTER_X (DISPLAY_WIDTH / 2)
#define CIRCLE_CENTER_Y (DISPLAY_HEIGHT / 2)
#define MAX_RIPPLES 50                 /* INCREASED from 20 */
#define RIPPLE_MAX_RADIUS 100
#define RIPPLE_EXPAND_SPEED 3.0f
#define RIPPLE_FADE_SPEED 0.05f

/* Color for each frequency band */
static const uint16_t BAND_COLORS[5] = {
    0xF800,     /* Bright Red */
    0x07E0,     /* Bright Green */
    0x001F,     /* Bright Blue */
    0xFFE0,     /* Bright Yellow */
    0xF81F,     /* Bright Magenta */
};

/* Structure for a single ripple */
typedef struct {
    int16_t x, y;           /* Changed to int16_t to catch underflow */
    float current_radius;
    float max_radius;
    uint16_t color;
    float opacity;
    uint8_t active;
    uint8_t band;
} Ripple_t;

/* Array of ripples */
static Ripple_t ripples[MAX_RIPPLES];
static uint32_t ripple_count = 0;
static uint32_t active_ripple_count = 0;  /* Track active ripples */

/* Current position along the circular path */
static float current_angle = 0.0f;
static float travel_speed = 0.05f;

/* Display dimensions */
static uint32_t display_width = 0;
static uint32_t display_height = 0;

/* ============================================================================
 * INITIALIZE RIPPLE SYSTEM
 * ============================================================================ */

static void Init_Ripples(void)
{
    ripple_count = 0;
    active_ripple_count = 0;
    current_angle = 0.0f;

    /* Initialize all ripples as inactive */
    for (int i = 0; i < MAX_RIPPLES; i++) {
        ripples[i].active = 0;
    }

    printf("[RIPPLES] Ripple system initialized (max %d ripples)\n\r", MAX_RIPPLES);
}

/* ============================================================================
 * SPAWN A RIPPLE AT CURRENT POSITION (SAFE)
 * ============================================================================ */

static void Spawn_Ripple(uint8_t band, float intensity)
{
    /* Find first inactive ripple */
    int spawn_index = -1;
    for (int i = 0; i < MAX_RIPPLES; i++) {
        if (!ripples[i].active) {
            spawn_index = i;
            break;
        }
    }

    /* If no space, don't spawn (prevents overflow) */
    if (spawn_index == -1) {
        if (active_ripple_count % 100 == 0) {
            printf("[RIPPLES] Warning: Max ripples reached (%d)\n\r", MAX_RIPPLES);
        }
        return;
    }

    Ripple_t *ripple = &ripples[spawn_index];

    /* Calculate position on circular path */
    int16_t x = CIRCLE_CENTER_X + (int16_t)(CIRCLE_PATH_RADIUS * cosf(current_angle));
    int16_t y = CIRCLE_CENTER_Y + (int16_t)(CIRCLE_PATH_RADIUS * sinf(current_angle));

    /* Size calculation */
    float min_radius = 15.0f;
    float size_scale = 80.0f;

    ripple->x = x;
    ripple->y = y;
    ripple->current_radius = 5.0f;
    ripple->max_radius = min_radius + (size_scale * intensity);

    if (ripple->max_radius > RIPPLE_MAX_RADIUS) {
        ripple->max_radius = RIPPLE_MAX_RADIUS;
    }

    ripple->color = BAND_COLORS[band];
    ripple->opacity = 1.0f;
    ripple->active = 1;
    ripple->band = band;

    active_ripple_count++;
}

/* ============================================================================
 * DRAW CIRCLE OUTLINE (with bounds checking)
 * ============================================================================ */

static void Draw_Circle_Outline(int16_t x0, int16_t y0, uint16_t radius, uint16_t color)
{
    if (radius == 0) return;

    if (radius < 10) {
        Display_DrawCircle(x0, y0, radius, color);
        return;
    }

    int16_t x = radius;
    int16_t y = 0;
    int16_t err = 0;

    while (x >= y) {
        /* Draw 8 symmetric points with bounds checking using int32_t */
        int32_t px, py;

        /* Point 1: (x0 + x, y0 + y) */
        px = (int32_t)x0 + x;
        py = (int32_t)y0 + y;
        if (px >= 0 && px < (int32_t)display_width && py >= 0 && py < (int32_t)display_height) {
            Display_DrawPixel((uint16_t)px, (uint16_t)py, color);
        }

        /* Point 2: (x0 + y, y0 + x) */
        px = (int32_t)x0 + y;
        py = (int32_t)y0 + x;
        if (px >= 0 && px < (int32_t)display_width && py >= 0 && py < (int32_t)display_height) {
            Display_DrawPixel((uint16_t)px, (uint16_t)py, color);
        }

        /* Point 3: (x0 - y, y0 + x) */
        px = (int32_t)x0 - y;
        py = (int32_t)y0 + x;
        if (px >= 0 && px < (int32_t)display_width && py >= 0 && py < (int32_t)display_height) {
            Display_DrawPixel((uint16_t)px, (uint16_t)py, color);
        }

        /* Point 4: (x0 - x, y0 + y) */
        px = (int32_t)x0 - x;
        py = (int32_t)y0 + y;
        if (px >= 0 && px < (int32_t)display_width && py >= 0 && py < (int32_t)display_height) {
            Display_DrawPixel((uint16_t)px, (uint16_t)py, color);
        }

        /* Point 5: (x0 - x, y0 - y) */
        px = (int32_t)x0 - x;
        py = (int32_t)y0 - y;
        if (px >= 0 && px < (int32_t)display_width && py >= 0 && py < (int32_t)display_height) {
            Display_DrawPixel((uint16_t)px, (uint16_t)py, color);
        }

        /* Point 6: (x0 - y, y0 - x) */
        px = (int32_t)x0 - y;
        py = (int32_t)y0 - x;
        if (px >= 0 && px < (int32_t)display_width && py >= 0 && py < (int32_t)display_height) {
            Display_DrawPixel((uint16_t)px, (uint16_t)py, color);
        }

        /* Point 7: (x0 + y, y0 - x) */
        px = (int32_t)x0 + y;
        py = (int32_t)y0 - x;
        if (px >= 0 && px < (int32_t)display_width && py >= 0 && py < (int32_t)display_height) {
            Display_DrawPixel((uint16_t)px, (uint16_t)py, color);
        }

        /* Point 8: (x0 + x, y0 - y) */
        px = (int32_t)x0 + x;
        py = (int32_t)y0 - y;
        if (px >= 0 && px < (int32_t)display_width && py >= 0 && py < (int32_t)display_height) {
            Display_DrawPixel((uint16_t)px, (uint16_t)py, color);
        }

        y += 1;
        err += 1 + 2 * y;
        if (2 * (err - x) + 1 > 0) {
            x -= 1;
            err += 1 - 2 * x;
        }
    }
}

/* ============================================================================
 * UPDATE RIPPLE SYSTEM
 * ============================================================================ */

static void Update_Ripples(AudioFeatures_t *features)
{
    if (features == NULL) return;

    /* Move along circular path */
    current_angle += travel_speed;
    if (current_angle > 2.0f * PI) {
        current_angle -= 2.0f * PI;
    }

    /* Thresholds for ripple spawning */
    float thresholds[5] = {
        0.03f,
        0.03f,
        0.02f,
        0.02f,
        0.02f,
    };

    /* Check each frequency band */
    for (int band = 0; band < 5; band++) {
        float energy = features->energy[band];

        if (energy > thresholds[band]) {
            /* Spawn probability (conservative to prevent overflow) */
            float spawn_probability;
            switch(band) {
                case 0: spawn_probability = energy * 50;  /* REDUCED from 80 */
                    break;
                case 1: spawn_probability = energy * 50;  /* REDUCED from 80 */
                    break;
                case 2: spawn_probability = energy * 60;  /* REDUCED from 100 */
                    break;
                case 3: spawn_probability = energy * 70;  /* REDUCED from 120 */
                    break;
                case 4: spawn_probability = energy * 80;  /* REDUCED from 150 */
                    break;
                default: spawn_probability = energy * 60;
                    break;
            }

            /* Clamp probability to max 100% */
            if (spawn_probability > 100.0f) {
                spawn_probability = 100.0f;
            }

            if (rand() % 100 < (int)spawn_probability) {
                Spawn_Ripple(band, energy);
            }
        }
    }

    /* Update all ripples */
    for (int i = 0; i < MAX_RIPPLES; i++) {
        Ripple_t *ripple = &ripples[i];

        if (!ripple->active) continue;

        /* Expand ripple */
        float expand_speed = RIPPLE_EXPAND_SPEED;
        if (ripple->band >= 2) {
            expand_speed *= 1.2f;
        }
        ripple->current_radius += expand_speed;

        /* Fade out */
        float fade_speed = RIPPLE_FADE_SPEED;
        if (ripple->band >= 2) {
            fade_speed *= 0.8f;
        }
        ripple->opacity -= fade_speed;

        /* Deactivate if done */
        if (ripple->opacity <= 0.0f || ripple->current_radius > ripple->max_radius * 1.5f) {
            ripple->active = 0;
            ripple->opacity = 0.0f;
            if (active_ripple_count > 0) {
                active_ripple_count--;
            }
        }
    }
}

/* ============================================================================
 * RENDER RIPPLE SYSTEM
 * ============================================================================ */

static void Render_Ripples(void)
{
    /* Draw circular path with bounds checking */
    for (float angle = 0; angle < 2.0f * PI; angle += 0.01f) {
        int32_t x = CIRCLE_CENTER_X + (int32_t)(CIRCLE_PATH_RADIUS * cosf(angle));
        int32_t y = CIRCLE_CENTER_Y + (int32_t)(CIRCLE_PATH_RADIUS * sinf(angle));

        if (x >= 0 && x < (int32_t)display_width && y >= 0 && y < (int32_t)display_height) {
            Display_DrawPixel((uint16_t)x, (uint16_t)y, 0x2104);
        }
    }

    /* Draw current position with bounds checking */
    int32_t current_x = CIRCLE_CENTER_X + (int32_t)(CIRCLE_PATH_RADIUS * cosf(current_angle));
    int32_t current_y = CIRCLE_CENTER_Y + (int32_t)(CIRCLE_PATH_RADIUS * sinf(current_angle));

    if (current_x >= 0 && current_x < (int32_t)display_width &&
        current_y >= 0 && current_y < (int32_t)display_height) {
        Display_DrawCircle((uint16_t)current_x, (uint16_t)current_y, 6, 0x0000);
        Display_DrawCircle((uint16_t)current_x, (uint16_t)current_y, 4, 0xFFFF);
    }

    /* Draw all active ripples */
    for (int i = 0; i < MAX_RIPPLES; i++) {
        Ripple_t *ripple = &ripples[i];

        if (!ripple->active || ripple->opacity <= 0.0f) continue;

        /* Adjust color based on opacity */
        uint8_t r = (ripple->color >> 11) & 0x1F;
        uint8_t g = (ripple->color >> 5) & 0x3F;
        uint8_t b = ripple->color & 0x1F;

        r = (uint8_t)(r * ripple->opacity);
        g = (uint8_t)(g * ripple->opacity);
        b = (uint8_t)(b * ripple->opacity);

        if (r < 1 && g < 1 && b < 1) continue;

        uint16_t faded_color = (r << 11) | (g << 5) | b;

        if (ripple->current_radius > 1) {
            /* Bounds check the ripple center and radius */
            if (ripple->x >= 0 && ripple->x < (int32_t)display_width &&
                ripple->y >= 0 && ripple->y < (int32_t)display_height) {
                Display_DrawCircleOutline((uint16_t)ripple->x, (uint16_t)ripple->y,
                                         (uint16_t)ripple->current_radius,
                                         faded_color);

                if (ripple->current_radius > 5) {
                    Draw_Circle_Outline(ripple->x, ripple->y,
                                       (uint16_t)ripple->current_radius - 1,
                                       faded_color);
                }
            }
        }
    }
}

/* ============================================================================
 * VISUALIZER MAIN FUNCTIONS
 * ============================================================================ */

void Visualizer_Init(void)
{
    srand(HAL_GetTick());

    display_width = BSP_LCD_GetXSize();
    display_height = BSP_LCD_GetYSize();

    Init_Ripples();
    Particle_System_Init();

    printf("[VISUALIZER] Circular ripple visualizer initialized\n\r");
    printf("[VISUALIZER] Path radius: %d, Max ripples: %d\n\r",
           CIRCLE_PATH_RADIUS, MAX_RIPPLES);
    printf("[VISUALIZER] Display: %lu x %lu\n\r", display_width, display_height);
    printf("[VISUALIZER] Particle system initialized\n\r");  /* ADD THIS LINE */
}

void Visualizer_Update(AudioFeatures_t *features)
{
    if (features == NULL) return;

    Update_Ripples(features);

    Particle_Check_Burst_Conditions(features);

    float delta_time = 0.033f;  /* ~30 FPS */
    Particle_System_Update(delta_time, features);
}

/* ============================================================================
 * UPDATE Visualizer_Render() function - FLICKER FIX
 * ============================================================================ */

void Visualizer_Render(void)
{
    Display_Clear(0x0000);

    Render_Ripples();

    Particle_System_Render_Center();

    Particle_System_Render_Particles_Only();

    Display_SwapBuffers();
}

void Visualizer_Run(void)
{
    while(1) {
        AudioFeatures_t *features = Audio_Analyzer_GetFeatures();
        Visualizer_Update(features);
        Visualizer_Render();
        HAL_Delay(33);
    }
}

void Visualizer_Test_Ripples(void)
{
    printf("[TEST] Testing all ripple colors...\n\r");

    for (int band = 0; band < 5; band++) {
        Spawn_Ripple(band, 0.5f);
        current_angle += 1.0f;

        printf("[TEST] Spawned band %d with color 0x%04X\n\r",
               band, BAND_COLORS[band]);

        Visualizer_Render();
        HAL_Delay(500);
    }
}

void Visualizer_SetParticleSensitivity(float sensitivity)
{
    /* sensitivity should be 0.5 (very sensitive) to 2.0 (insensitive) */
    float kick_threshold = 0.3f * sensitivity;
    float onset_threshold = 0.4f * sensitivity;
    float energy_threshold = 0.6f * sensitivity;

    Particle_System_SetBurstThreshold(kick_threshold, onset_threshold, energy_threshold);

    printf("[VISUALIZER] Particle sensitivity set to %.2f\n\r", sensitivity);
}

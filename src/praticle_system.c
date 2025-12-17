
/* ============================================================================
 * PARTICLE SYSTEM FOR AUDIO VISUALIZATION
 * ============================================================================
 *
 * Features:
 * - Multi-trigger burst system (kick, onset, energy spikes)
 * - Colorful particles based on frequency bands
 * - Pulsing center circle
 * - Gravity and drag physics
 *
 * ============================================================================ */

#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include "audio_analyzer.h"
#include "display_driver.h"
#include "colors.h"

#ifndef PI
#define PI 3.14159265358979f
#endif

/* ============================================================================
 * PARTICLE CONFIGURATION
 * ============================================================================ */

#define MAX_PARTICLES 200
#define CENTER_X 400
#define CENTER_Y 240
#define BURST_SPEED 3.0f
#define PARTICLE_LIFETIME 1.5f  /* seconds - longer lifetime to see full travel */

/* Color palette for particles (one per frequency band) */
static const uint16_t PARTICLE_COLORS[5] = {
    0xF800,     /* Red - Sub-bass */
    0xFC00,     /* Orange - Bass */
    0xFFE0,     /* Yellow - Mids */
    0x07E0,     /* Green - High-Mids */
    0x001F,     /* Blue - Treble */
};

/* ============================================================================
 * PARTICLE DATA STRUCTURE
 * ============================================================================ */

typedef struct {
    float x, y;              /* Position */
    float vx, vy;            /* Velocity */
    float lifetime;          /* Current lifetime (0 = dead) */
    float max_lifetime;      /* Max lifetime for fading */
    uint16_t color;          /* Particle color */
    uint8_t active;          /* Is this particle alive? */
    uint8_t band;            /* Frequency band that created it */
} Particle_t;

/* Particle array and state */
static Particle_t particles[MAX_PARTICLES];
static uint32_t active_particles = 0;

/* Center circle state */
typedef struct {
    float radius;            /* Current radius */
    float target_radius;     /* Target radius (driven by energy) */
    float pulse_speed;       /* How fast it grows/shrinks */
} PulseCircle_t;

static PulseCircle_t pulse_circle = {
    .radius = 20.0f,
    .target_radius = 20.0f,
    .pulse_speed = 2.0f
};

/* Burst trigger thresholds */
typedef struct {
    float kick_threshold;     /* Bass kick detection */
    float onset_threshold;    /* Transient detection */
    float energy_threshold;   /* High energy spike */
} BurstThresholds_t;

static BurstThresholds_t thresholds = {
    .kick_threshold = 0.4f,    /* Lowered from 0.5f - less sensitive */
    .onset_threshold = 0.3f,   /* Lowered from 0.45f - more sensitive */
    .energy_threshold = 0.5f   /* Lowered from 0.65f - more sensitive */
};

/* ============================================================================
 * INITIALIZATION
 * ============================================================================ */

void Particle_System_Init(void)
{
    printf("[PARTICLES] Initializing particle system...\n\r");

    for (int i = 0; i < MAX_PARTICLES; i++) {
        particles[i].active = 0;
        particles[i].lifetime = 0.0f;
    }

    active_particles = 0;
    pulse_circle.radius = 20.0f;
    pulse_circle.target_radius = 20.0f;

    printf("[PARTICLES] Particle system ready (max %d particles)\n\r", MAX_PARTICLES);
}

/* ============================================================================
 * PARTICLE SPAWNING
 * ============================================================================ */

/**
 * Spawn a burst of particles
 * @param count: Number of particles to spawn
 * @param band: Frequency band (0-4)
 * @param intensity: Burst intensity (0-1)
 */
static void Spawn_Particle_Burst(uint32_t count, uint8_t band, float intensity)
{
    if (band >= 5) return;

    for (uint32_t i = 0; i < count; i++) {
        /* Find inactive particle */
        int spawn_idx = -1;
        for (int j = 0; j < MAX_PARTICLES; j++) {
            if (!particles[j].active) {
                spawn_idx = j;
                break;
            }
        }

        if (spawn_idx == -1) break;  /* Out of particles */

        Particle_t *p = &particles[spawn_idx];

        /* Random direction (full circle) - truly random in all directions */
        float angle = ((float)rand() / (float)RAND_MAX) * 2.0f * PI;
        float speed = BURST_SPEED * (0.5f + 2.0f * ((float)rand() / (float)RAND_MAX)) * intensity;

        p->x = CENTER_X + 5.0f;
        p->y = CENTER_Y + 5.0f;
        p->vx = cosf(angle) * speed;
        p->vy = sinf(angle) * speed - 0.5f;  /* Slight upward bias only */
        p->lifetime = PARTICLE_LIFETIME;
        p->max_lifetime = PARTICLE_LIFETIME;
        p->color = PARTICLE_COLORS[band];
        p->band = band;
        p->active = 1;

        active_particles++;
    }
}

/* ============================================================================
 * BURST TRIGGERS
 * ============================================================================ */

/**
 * Check for burst conditions and spawn particles
 */
void Particle_Check_Burst_Conditions(AudioFeatures_t *features)
{
    if (features == NULL) return;

    /* TRIGGER 1: Bass kick detection (sub-bass spike) */
    if (features->bass_kick > thresholds.kick_threshold) {
        uint32_t burst_count = (uint32_t)(features->bass_kick * 10.0f);  /* Reduced from 15 */
        Spawn_Particle_Burst(burst_count, 0, features->bass_kick);  /* Red particles */
    }

    /* TRIGGER 2: Transient/onset detection (snare, hi-hat, impact) */
    if (features->onset_strength > thresholds.onset_threshold) {
        uint32_t burst_count = (uint32_t)(features->onset_strength * 15.0f);  /* Reduced from 20 */
        Spawn_Particle_Burst(burst_count, 3, features->onset_strength);  /* Green particles */
    }

    /* TRIGGER 3: High energy spikes in treble (excitement/highs) */
    if (features->energy[4] > thresholds.energy_threshold) {
        uint32_t burst_count = (uint32_t)(features->energy[4] * 12.0f);  /* Reduced from 15 */
        Spawn_Particle_Burst(burst_count, 4, features->energy[4]);  /* Blue particles */
    }

    /* TRIGGER 4: Mid-range energy spike (melodic content) */
    if (features->energy[2] > thresholds.energy_threshold) {
        uint32_t burst_count = (uint32_t)(features->energy[2] * 8.0f);   /* Reduced from 10 */
        Spawn_Particle_Burst(burst_count, 2, features->energy[2]);  /* Yellow particles */
    }
}

/* ============================================================================
 * PARTICLE PHYSICS & UPDATES
 * ============================================================================ */

/**
 * Update all particles (physics, lifetime, etc)
 */
void Particle_System_Update(float delta_time, AudioFeatures_t *features)
{
    if (features == NULL) delta_time = 0.033f;  /* ~30ms frame */

    /* Update pulsing center circle */
    {
        /* Target radius driven by overall energy */
        float overall_energy = 0.0f;
        for (int i = 0; i < 5; i++) {
            overall_energy += features->energy[i];
        }
        overall_energy /= 5.0f;

        pulse_circle.target_radius = 30.0f + (overall_energy * 120.0f);  /* 30-150 pixel radius */

        /* Smoothly animate to target */
        if (pulse_circle.radius < pulse_circle.target_radius) {
            pulse_circle.radius += pulse_circle.pulse_speed * delta_time * 60.0f;
            if (pulse_circle.radius > pulse_circle.target_radius) {
                pulse_circle.radius = pulse_circle.target_radius;
            }
        } else if (pulse_circle.radius > pulse_circle.target_radius) {
            pulse_circle.radius -= pulse_circle.pulse_speed * delta_time * 60.0f;
            if (pulse_circle.radius < pulse_circle.target_radius) {
                pulse_circle.radius = pulse_circle.target_radius;
            }
        }
    }

    /* Update all particles */
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle_t *p = &particles[i];

        if (!p->active) continue;

        /* Apply drag (air resistance) - slows particles naturally */
        p->vx *= 0.98f;
        p->vy *= 0.98f;

        /* NO GRAVITY - particles travel in their burst direction until they fade */

        /* Update position */
        p->x += p->vx;
        p->y += p->vy;

        /* Update lifetime */
        p->lifetime -= delta_time;

        /* Deactivate if dead */
        if (p->lifetime <= 0.0f) {
            p->active = 0;
            if (active_particles > 0) {
                active_particles--;
            }
        }
    }
}

/* ============================================================================
 * PARTICLE RENDERING
 * ============================================================================ */

/**
 * Render all particles and pulsing center circle
 */
void Particle_System_Render(void)
{
    /* Draw pulsing center circle */
    {
        uint16_t radius = (uint16_t)pulse_circle.radius;

        /* Main circle (dark gray) */
        Display_DrawCircle(CENTER_X, CENTER_Y, radius, 0x4208);  /* Dark gray */

        /* Outer glow circle (slightly lighter gray) */
        if (radius > 2) {
            Display_DrawCircleOutline(CENTER_X, CENTER_Y, radius + 2, 0x6318);  /* Medium gray */
        }

        /* Inner highlight (darker) */
        if (radius > 5) {
            Display_DrawCircle(CENTER_X, CENTER_Y, radius - 3, 0x2104);  /* Very dark gray */
        }
    }

    /* Draw all active particles */
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle_t *p = &particles[i];

        if (!p->active || p->lifetime <= 0.0f) continue;

        /* Calculate fade based on lifetime (fade out at end) */
        float fade = p->lifetime / p->max_lifetime;

        /* Fade color opacity */
        uint8_t r = (p->color >> 11) & 0x1F;
        uint8_t g = (p->color >> 5) & 0x3F;
        uint8_t b = p->color & 0x1F;

        r = (uint8_t)(r * fade);
        g = (uint8_t)(g * fade);
        b = (uint8_t)(b * fade);

        uint16_t faded_color = (r << 11) | (g << 5) | b;

        /* Draw particle as small circle (2-3 pixels) */
        uint16_t px = (uint16_t)p->x;
        uint16_t py = (uint16_t)p->y;

        /* Bounds check */
        if (px >= 0 && px < 800 && py >= 0 && py < 480) {
            /* Draw particle as larger dot (more visible) */
            Display_DrawPixel(px, py, faded_color);
            Display_DrawPixel(px + 1, py, faded_color);
            Display_DrawPixel(px, py + 1, faded_color);
            Display_DrawPixel(px + 1, py + 1, faded_color);

            /* Draw trail */
            if (fade > 0.5f) {
                int32_t trail_x = (int32_t)p->x - (int32_t)(p->vx * 0.8f);
                int32_t trail_y = (int32_t)p->y - (int32_t)(p->vy * 0.8f);

                if (trail_x >= 0 && trail_x < 800 && trail_y >= 0 && trail_y < 480) {
                    uint16_t trail_color = (r >> 1) << 11 | (g >> 1) << 5 | (b >> 1);
                    Display_DrawPixel((uint16_t)trail_x, (uint16_t)trail_y, trail_color);
                }
            }
        }
    }
}

/**
 * Render ONLY the pulsing center circle (for independent updates)
 * Call this separately from the main visualizer render
 */
void Particle_System_Render_Center(void)
{
    /* Draw pulsing center circle */
    {
        uint16_t radius = (uint16_t)pulse_circle.radius;

        /* Main circle (dark gray) */
        Display_DrawCircle(CENTER_X, CENTER_Y, radius, 0x4208);  /* Dark gray */

        /* Outer glow circle (black outline) */
        if (radius > 2) {
            Display_DrawCircleOutline(CENTER_X, CENTER_Y, radius + 2, 0x0000);  /* Black */
        }

        /* Inner highlight (light gray) */
        if (radius > 5) {
            Display_DrawCircle(CENTER_X, CENTER_Y, radius - 3, 0xCE79);  /* Light gray */
        }
    }
}

/**
 * Render ONLY the particles (without center circle)
 */
void Particle_System_Render_Particles_Only(void)
{
    /* Draw all active particles */
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle_t *p = &particles[i];

        if (!p->active || p->lifetime <= 0.0f) continue;

        /* Calculate fade based on lifetime (fade out at end) */
        float fade = p->lifetime / p->max_lifetime;

        /* Fade color opacity */
        uint8_t r = (p->color >> 11) & 0x1F;
        uint8_t g = (p->color >> 5) & 0x3F;
        uint8_t b = p->color & 0x1F;

        r = (uint8_t)(r * fade);
        g = (uint8_t)(g * fade);
        b = (uint8_t)(b * fade);

        uint16_t faded_color = (r << 11) | (g << 5) | b;

        /* Draw particle as small circle (2-3 pixels) */
        uint16_t px = (uint16_t)p->x;
        uint16_t py = (uint16_t)p->y;

        /* Bounds check */
        if (px >= 0 && px < 800 && py >= 0 && py < 480) {
            /* Draw particle as larger dot (more visible) */
            Display_DrawPixel(px, py, faded_color);
            Display_DrawPixel(px + 1, py, faded_color);
            Display_DrawPixel(px, py + 1, faded_color);
            Display_DrawPixel(px + 1, py + 1, faded_color);

            /* Draw trail */
            if (fade > 0.5f) {
                int32_t trail_x = (int32_t)p->x - (int32_t)(p->vx * 0.8f);
                int32_t trail_y = (int32_t)p->y - (int32_t)(p->vy * 0.8f);

                if (trail_x >= 0 && trail_x < 800 && trail_y >= 0 && trail_y < 480) {
                    uint16_t trail_color = (r >> 1) << 11 | (g >> 1) << 5 | (b >> 1);
                    Display_DrawPixel((uint16_t)trail_x, (uint16_t)trail_y, trail_color);
                }
            }
        }
    }
}

/* ============================================================================
 * PUBLIC API
 * ============================================================================ */

uint32_t Particle_System_GetActiveCount(void)
{
    return active_particles;
}

void Particle_System_SetBurstThreshold(float kick, float onset, float energy)
{
    if (kick >= 0.0f) thresholds.kick_threshold = kick;
    if (onset >= 0.0f) thresholds.onset_threshold = onset;
    if (energy >= 0.0f) thresholds.energy_threshold = energy;
}

float Particle_System_GetPulseRadius(void)
{
    return pulse_circle.radius;
}

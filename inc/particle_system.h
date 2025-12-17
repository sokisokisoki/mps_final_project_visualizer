#ifndef PARTICLE_SYSTEM_H
#define PARTICLE_SYSTEM_H

#include "audio_analyzer.h"
#include <stdint.h>

/* ============================================================================
 * PARTICLE SYSTEM API
 * ============================================================================
 *
 * Features:
 * - Multi-color particles burst from center
 * - Pulsing center circle responsive to energy
 * - 4 different burst triggers:
 *   1. Bass kicks (red particles)
 *   2. Transient/onset (green particles)
 *   3. Treble energy spikes (blue particles)
 *   4. Mid-range melody (yellow particles)
 * - Physics: gravity, drag, velocity
 * - Particle trails and fading
 *
 * ============================================================================ */

/**
 * Initialize the particle system
 * Call once during startup
 */
void Particle_System_Init(void);

/**
 * Check audio features for burst triggers and spawn particles
 *
 * @param features: Audio features from analyzer
 *
 * Automatically spawns particles based on:
 * - Bass kick detection (red)
 * - Onset/transient detection (green)
 * - Treble energy spikes (blue)
 * - Mid-range energy spikes (yellow)
 *
 * Call this before Particle_System_Update()
 */
void Particle_Check_Burst_Conditions(AudioFeatures_t *features);

/**
 * Update all particle physics and lifetime
 *
 * @param delta_time: Time elapsed since last frame (in seconds, approx 0.033 for 30 FPS)
 * @param features: Audio features (for pulsing center circle)
 *
 * Updates:
 * - Particle position based on velocity
 * - Gravity and drag physics
 * - Particle lifetime and fading
 * - Pulsing center circle size based on overall energy
 *
 * Call once per frame, before Particle_System_Render()
 */
void Particle_System_Update(float delta_time, AudioFeatures_t *features);

/**
 * Render all particles and the pulsing center circle
 *
 * Call once per frame after Display_Clear()
 */
void Particle_System_Render(void);

/**
 * Render ONLY the pulsing center circle (separate update)
 *
 * Use this if you want to update the center circle more frequently
 * than the particles (e.g., every frame instead of every 20ms)
 */
void Particle_System_Render_Center(void);

/**
 * Render ONLY the particles (without center circle)
 *
 * Use this in conjunction with Particle_System_Render_Center() for
 * independent control over what gets rendered when
 */
void Particle_System_Render_Particles_Only(void);

/**
 * Get current number of active particles
 * @return Number of particles currently alive
 */
uint32_t Particle_System_GetActiveCount(void);

/**
 * Adjust burst trigger thresholds
 *
 * @param kick: Bass kick threshold (0.0-1.0), or negative to keep current
 * @param onset: Onset/transient threshold (0.0-1.0), or negative to keep current
 * @param energy: High energy spike threshold (0.0-1.0), or negative to keep current
 *
 * Default values:
 * - kick: 0.3
 * - onset: 0.4
 * - energy: 0.6
 *
 * Lower values = more sensitive (more bursts)
 * Higher values = less sensitive (fewer bursts)
 *
 * Example:
 *   Particle_System_SetBurstThreshold(0.2f, -1.0f, 0.5f);  // Adjust kick and energy
 */
void Particle_System_SetBurstThreshold(float kick, float onset, float energy);

/**
 * Get current pulsing circle radius
 * @return Radius in pixels
 */
float Particle_System_GetPulseRadius(void);

#endif /* PARTICLE_SYSTEM_H */

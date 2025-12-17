#ifndef SIMULATED_AUDIO_H
#define SIMULATED_AUDIO_H

#include <stdint.h>

/* ============================================================================
 * CONFIGURATION
 * ============================================================================ */

#define SAMPLE_RATE 16000           /* Audio sample rate in Hz */
#define FFT_SIZE 512                /* FFT window size */
#define NUM_SINE_WAVES 3            /* Number of sine wave generators */

/* ============================================================================
 * DATA STRUCTURES
 * ============================================================================ */

/**
 * Sine wave generator for synthetic audio
 * Each generator produces a sine wave at a specific frequency
 */
typedef struct {
    float frequency;      /**< Frequency in Hz */
    float amplitude;      /**< Amplitude (0.0 - 1.0) */
    float phase;          /**< Current phase in radians */
} SineGenerator_t;

/* ============================================================================
 * PUBLIC API
 * ============================================================================ */

/**
 * Generate a block of synthetic audio samples
 *
 * Combines multiple sine waves (100 Hz, 500 Hz, 2000 Hz) to create
 * realistic audio for testing the visualization pipeline.
 *
 * @param output_buffer: Pointer to output buffer for PCM samples
 * @param num_samples: Number of samples to generate
 *
 * @note Each sample is a 16-bit signed integer (PCM format)
 * @note The generators maintain state between calls for phase continuity
 *
 * Example:
 *   int16_t audio_buffer[512];
 *   Generate_Synthetic_Audio(audio_buffer, 512);
 */
void Generate_Synthetic_Audio(int16_t *output_buffer, uint32_t num_samples);

/**
 * Add noise to an audio buffer
 *
 * Adds pseudo-random noise to make synthetic audio more realistic.
 * Uses a linear congruential generator for deterministic (reproducible) noise.
 *
 * @param buffer: Pointer to audio buffer to add noise to (modified in-place)
 * @param num_samples: Number of samples in buffer
 * @param noise_level: Noise amplitude as fraction of full scale (0.0 - 1.0)
 *                     0.0 = no noise, 0.1 = 10% noise level
 *
 * @note The function clamps output to 16-bit signed range to prevent overflow
 * @note Noise is added in-place, modifying the input buffer
 *
 * Example:
 *   Add_Noise(audio_buffer, 512, 0.1f);  // Add 10% noise
 */
void Add_Noise(int16_t *buffer, uint32_t num_samples, float noise_level);

/**
 * Run complete simulated audio test
 *
 * Generates and displays synthetic audio without requiring a real microphone.
 * Outputs statistics and demonstrates the audio generation capability.
 *
 * @note This function uses printf() to print results to UART
 * @note Useful for testing FFT and visualization without hardware
 * @note Generates 10 blocks of synthetic audio (FFT_SIZE samples each)
 *
 * Example:
 *   Simulated_Audio_Test();
 */
void Simulated_Audio_Test(void);

#endif

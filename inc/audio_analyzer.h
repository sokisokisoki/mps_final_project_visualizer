#ifndef AUDIO_ANALYZER_H
#define AUDIO_ANALYZER_H

#include "stm32f769xx.h"
#include "stm32f7xx_hal.h"
#include "arm_math.h"
#include <stdint.h>

/* ============================================================================
 * CONFIGURATION
 * ============================================================================ */

#define FFT_SIZE 512
#define FFT_OUTPUT_SIZE (FFT_SIZE / 2)
#define AUDIO_SAMPLE_RATE 16000

/* ============================================================================
 * DATA STRUCTURES
 * ============================================================================ */

/**
 * AudioFeatures_t: Real-time extracted features from audio
 *
 * All values normalized to 0-1 range for easy mapping to visuals
 * Includes smoothing to reduce jitter and provide responsive feedback
 */
typedef struct {
    /* Frequency band energy (0-1), with exponential smoothing applied */
    float energy[5];            /**< Sub-bass, Bass, Mids, High-Mids, Treble */

    /* Spectral centroid (0-1): perceptual brightness */
    /* 0 = dark/bass-heavy, 1 = bright/treble-heavy */
    float spectral_centroid;

    /* Spectral spread (0-1): complexity/richness */
    /* 0 = pure tone, 1 = very complex/noisy */
    float spectral_spread;

    /* Onset strength (0-1): transient/beat detection */
    /* 1.0 = sudden energy spike (beat, kick, snare) */
    float onset_strength;

    /* Bass kick (0-1): sub-bass transient detection */
    /* 1.0 = kick drum / sub-bass impact */
    float bass_kick;

} AudioFeatures_t;

/* ============================================================================
 * PUBLIC API
 * ============================================================================ */

/**
 * Initialize the FFT engine and pre-compute window function
 *
 * Call once during startup, after Audio_Capture_Init()
 *
 * Sets up:
 * - ARM CMSIS-DSP FFT (arm_rfft_fast_instance_f32)
 * - Hann window coefficients (pre-computed for efficiency)
 * - Spectral history buffers (for onset/kick detection)
 * - Energy smoothing state
 *
 * Example:
 *   Audio_Analyzer_Init();
 */
void Audio_Analyzer_Init(void);

/**
 * Process an audio window and extract features
 *
 * @param pcm_samples: Pointer to FFT_SIZE (512) samples of 16-bit PCM audio
 *
 * The PCM samples should be in range [-32768, 32767]
 * After calling this, use Audio_Analyzer_GetFeatures() to retrieve results
 *
 * Processing pipeline:
 * 1. Apply Hann window to input (reduce spectral leakage)
 * 2. Compute FFT (arm_rfft_fast_f32, real FFT)
 * 3. Calculate magnitude spectrum (arm_cmplx_mag_f32)
 * 4. Extract features:
 *    - Band energies (with exponential smoothing)
 *    - Spectral centroid (brightness)
 *    - Spectral spread (complexity)
 *    - Onset strength (beat detection)
 *    - Bass kick (sub-bass transient)
 *
 * Typical usage:
 *   int16_t audio_window[FFT_SIZE];  // 512 samples from microphone
 *   Audio_Analyzer_Process(audio_window);
 *   AudioFeatures_t *features = Audio_Analyzer_GetFeatures();
 *   Visualizer_Update(features);
 *
 * Timing:
 *   - FFT computation: ~2-3ms (ARM optimized)
 *   - Feature extraction: <1ms
 *   - Total: <4ms (well within 30 FPS budget of 33ms)
 */
void Audio_Analyzer_Process(int16_t *pcm_samples);

/**
 * Get the current extracted audio features
 *
 * @return Pointer to AudioFeatures_t struct (always valid after Init)
 *
 * Call this after Audio_Analyzer_Process() to get the latest features
 * The returned features include:
 * - energy[5]: Normalized band energies (0-1) with smoothing applied
 * - spectral_centroid: Brightness indicator (0-1)
 * - spectral_spread: Complexity indicator (0-1)
 * - onset_strength: Beat/transient detector (0-1)
 * - bass_kick: Sub-bass kick detector (0-1)
 *
 * Example:
 *   AudioFeatures_t *features = Audio_Analyzer_GetFeatures();
 *   printf("Bass energy: %.2f\n", features->energy[1]);
 *   printf("Kick detected: %.2f\n", features->bass_kick);
 */
AudioFeatures_t* Audio_Analyzer_GetFeatures(void);

/**
 * Debug: Get raw magnitude spectrum
 *
 * @return Pointer to magnitude array (FFT_OUTPUT_SIZE = 256 floats)
 *
 * Useful for:
 * - Debugging FFT output
 * - Plotting spectrum
 * - Advanced frequency analysis
 *
 * Each element represents magnitude at bin k:
 * frequency = k * (AUDIO_SAMPLE_RATE / FFT_SIZE) = k * 31.25 Hz
 *
 * Example:
 *   float32_t *mag = Audio_Analyzer_GetMagnitude();
 *   printf("Magnitude at 1 kHz (bin 32): %.2f\n", mag[32]);
 */
float32_t* Audio_Analyzer_GetMagnitude(void);

/**
 * Debug: Get a specific frequency band energy
 *
 * @param band_index: 0-4
 *   0 = Sub-bass (0-100 Hz)
 *   1 = Bass (100-300 Hz)
 *   2 = Mids (300-1000 Hz)
 *   3 = High-Mids (1000-4000 Hz)
 *   4 = Treble (4000-8000 Hz)
 *
 * @return Energy in that band (0-1), or 0 if invalid band
 *
 * Example:
 *   float bass_energy = Audio_Analyzer_GetBandEnergy(1);
 *   if (bass_energy > 0.5f) {
 *       printf("Strong bass detected!\n");
 *   }
 */
float32_t Audio_Analyzer_GetBandEnergy(uint8_t band_index);

/* ============================================================================
 * CONFIGURATION & TUNING
 * ============================================================================
 *
 * To adjust visualization responsiveness, modify the smoothing coefficient
 * in audio_analyzer.c:
 *
 *   energy_smooth.alpha = 0.15f;  // Current default
 *
 * Alpha values:
 *   0.05-0.10:  Very smooth (sluggish response, clean visualization)
 *   0.15-0.20:  Balanced (default, recommended)
 *   0.30-0.50:  Responsive (sensitive, more jitter)
 *   1.0:        No smoothing (raw, very jittery)
 *
 * Formula: smooth = alpha * new + (1 - alpha) * old
 * ============================================================================ */

#endif /* AUDIO_ANALYZER_H */

#include "audio_analyzer.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

#ifndef PI
#define PI 3.14159265358979f
#endif

/* ============================================================================
 * INTERNAL STATE & BUFFERS
 * ============================================================================ */

/* FFT engine instance */
static arm_rfft_fast_instance_f32 fft_instance;

/* Input/output buffers for FFT processing */
static float32_t fft_input[FFT_SIZE];
static float32_t fft_output[FFT_SIZE];     /* Complex output: [Re0, Im0, Re1, Im1, ...] */
static float32_t magnitude[FFT_OUTPUT_SIZE];

/* Feature output (what gets returned to visualizer) */
static AudioFeatures_t current_features;

/* Hann window coefficients (precomputed at init) */
static float32_t hann_window[FFT_SIZE];

/* Previous magnitude spectrum (for onset/beat detection) */
static float32_t prev_magnitude[FFT_OUTPUT_SIZE];
static float32_t prev_energy = 0.0f;

/* Smoothing filter state for band energies */
typedef struct {
    float32_t energy[5];
    float32_t alpha;  /* Smoothing coefficient (0.0-1.0) */
} EnergySmoothing_t;

static EnergySmoothing_t energy_smooth = {
    .alpha = 0.5f  /* Higher = more responsive, Lower = smoother */
};

/* Forward declarations */
static void Extract_Features(void);

/* ============================================================================
 * FREQUENCY BAND DEFINITIONS
 * ============================================================================
 *
 * With 512-point FFT at 16 kHz sample rate:
 * - Bin width = 16000 / 512 = 31.25 Hz per bin
 * - Nyquist frequency = 8000 Hz
 * - Total bins = 256 (0 to 256 represent DC to Nyquist)
 *
 * Band mapping:
 * - Sub-bass (0-100 Hz): bins 0-3
 * - Bass (100-300 Hz): bins 3-10
 * - Mids (300-1000 Hz): bins 10-32
 * - High-Mids (1000-4000 Hz): bins 32-128
 * - Treble (4000+ Hz): bins 128-256
 * ============================================================================ */

typedef struct {
    uint16_t start;
    uint16_t end;
} FreqBand_t;

static const FreqBand_t freq_bands[5] = {
    {0,   3},      /* Sub-bass: 0-100 Hz */
    {3,   10},     /* Bass: 100-300 Hz */
    {10,  32},     /* Mids: 300-1000 Hz */
    {32,  128},    /* High-Mids: 1000-4000 Hz */
    {128, 256}     /* Treble: 4000-8000 Hz */
};

/* ============================================================================
 * INITIALIZATION
 * ============================================================================ */

/**
 * Initialize the FFT engine and precompute window function
 */
void Audio_Analyzer_Init(void)
{
    printf("[ANALYZER] ========================================\n\r");
    printf("[ANALYZER] FFT Analyzer Initialization\n\r");
    printf("[ANALYZER] ========================================\n\r");

    /* Step 1: Initialize FFT engine */
    printf("[ANALYZER] Initializing FFT (CMSIS-DSP)...\n\r");
    arm_rfft_fast_init_f32(&fft_instance, FFT_SIZE);
    printf("[ANALYZER] FFT initialized: size=%d\n\r", FFT_SIZE);

    /* Step 2: Pre-compute Hann window coefficients */
    printf("[ANALYZER] Pre-computing Hann window...\n\r");
    for (int i = 0; i < FFT_SIZE; i++) {
        float normalized_i = (float)i / (FFT_SIZE - 1);
        hann_window[i] = 0.5f * (1.0f - cosf(2.0f * PI * normalized_i));
    }
    printf("[ANALYZER] Hann window ready\n\r");

    /* Step 3: Initialize spectrum history for onset detection */
    printf("[ANALYZER] Initializing spectral history...\n\r");
    memset(prev_magnitude, 0, sizeof(prev_magnitude));
    memset(&current_features, 0, sizeof(current_features));
    memset(energy_smooth.energy, 0, sizeof(energy_smooth.energy));

    printf("[ANALYZER] ========================================\n\r");
    printf("[ANALYZER] Configuration:\n\r");
    printf("[ANALYZER]   FFT Size:           %d samples\n\r", FFT_SIZE);
    printf("[ANALYZER]   Sample Rate:        %d Hz\n\r", AUDIO_SAMPLE_RATE);
    printf("[ANALYZER]   Bin Width:          %.2f Hz\n\r",
           (double)AUDIO_SAMPLE_RATE / FFT_SIZE);
    printf("[ANALYZER]   Output Bins:        %d\n\r", FFT_OUTPUT_SIZE);
    printf("[ANALYZER]   Frequency Bands:    5\n\r");
    printf("[ANALYZER]   Energy Smoothing:   %.2f\n\r", (double)energy_smooth.alpha);
    printf("[ANALYZER] ========================================\n\r\n\r");
}

/* ============================================================================
 * FREQUENCY BAND ANALYSIS
 * ============================================================================ */

/**
 * Calculate RMS energy in a frequency band
 * Returns normalized value 0-1 with exponential smoothing
 */
static float32_t Calculate_Band_Energy(uint16_t start_bin, uint16_t end_bin, uint16_t band_index)
{
    float32_t sum = 0.0f;
    uint16_t count = end_bin - start_bin;

    if (count == 0) return 0.0f;

    /* Sum magnitude spectrum in this band */
    for (uint16_t i = start_bin; i < end_bin; i++) {
        if (i < FFT_OUTPUT_SIZE) {
            sum += magnitude[i];
        }
    }

    /* Calculate average magnitude */
    float32_t avg = sum / count;

    /* Normalize to 0-1 range
     * ADJUSTED: Use lower normalization factor to increase sensitivity
     * Old: 60 (very insensitive)
     * New: 20 (much more responsive) */
    float32_t normalized = avg / 20.0f;
    normalized = fminf(normalized, 1.0f);
    normalized = fmaxf(normalized, 0.0f);

    /* Apply exponential smoothing to reduce jitter
     * ADJUSTED: Use 0.25 for faster response
     * Old: 0.15 (sluggish)
     * New: 0.25 (more responsive) */
    float32_t smoothed = (0.25f * normalized) +
                        (0.75f * energy_smooth.energy[band_index]);

    /* Store for next frame */
    energy_smooth.energy[band_index] = smoothed;

    return smoothed;
}

/**
 * Calculate spectral centroid (perceptual brightness)
 * Returns 0-1, where 0 = dark/bass and 1 = bright/treble
 */
static float32_t Calculate_Spectral_Centroid(void)
{
    float32_t numerator = 0.0f;
    float32_t denominator = 0.0f;

    for (uint16_t i = 0; i < FFT_OUTPUT_SIZE; i++) {
        numerator += (float32_t)i * magnitude[i];
        denominator += magnitude[i];
    }

    if (denominator < 1e-6f) return 0.5f;

    float32_t centroid = numerator / denominator;

    /* Normalize to 0-1 (Nyquist is at FFT_OUTPUT_SIZE) */
    return fminf(centroid / FFT_OUTPUT_SIZE, 1.0f);
}

/**
 * Calculate spectral spread (signal complexity indicator)
 * High spread = complex/noisy, Low spread = pure tone
 */
static float32_t Calculate_Spectral_Spread(void)
{
    float32_t numerator = 0.0f;
    float32_t denominator = 0.0f;
    float32_t centroid = Calculate_Spectral_Centroid();
    float32_t centroid_bin = centroid * FFT_OUTPUT_SIZE;

    for (uint16_t i = 0; i < FFT_OUTPUT_SIZE; i++) {
        float32_t deviation = (float32_t)i - centroid_bin;
        numerator += magnitude[i] * (deviation * deviation);
        denominator += magnitude[i];
    }

    if (denominator < 1e-6f) return 0.0f;

    float32_t spread = sqrtf(numerator / denominator);

    /* Normalize to 0-1 */
    return fminf(spread / (FFT_OUTPUT_SIZE / 2), 1.0f);
}

/**
 * Detect transients/onsets (sudden energy increase = beat/impact)
 */
static float32_t Detect_Onset(void)
{
    /* Calculate current total energy across all frequencies */
    float32_t current_energy = 0.0f;
    for (uint16_t i = 0; i < FFT_OUTPUT_SIZE; i++) {
        current_energy += magnitude[i];
    }

    /* Compare to previous frame's energy */
    float32_t ratio = (prev_energy > 1e-6f) ? (current_energy / prev_energy) : 1.0f;

    /* Onset strength: how much energy increased
     * Threshold at 1.2x means 20% increase = onset
     * Scale by 2 to compress dynamic range */
    float32_t onset = fmaxf(0.0f, (ratio - 1.2f) / 2.0f);
    onset = fminf(onset, 1.0f);

    prev_energy = current_energy;

    return onset;
}

/**
 * Detect bass kicks (sudden sub-bass energy spike)
 * Useful for triggering visual impacts
 */
static float32_t Detect_Bass_Kick(void)
{
    /* Get current sub-bass band energy (bins 0-3) */
    float32_t current_bass = 0.0f;
    for (uint16_t i = freq_bands[0].start; i < freq_bands[0].end; i++) {
        current_bass += magnitude[i];
    }
    current_bass /= (freq_bands[0].end - freq_bands[0].start);
    current_bass = fminf(current_bass / 50.0f, 1.0f);

    /* Get previous sub-bass energy */
    float32_t prev_bass = 0.0f;
    for (uint16_t i = freq_bands[0].start; i < freq_bands[0].end; i++) {
        prev_bass += prev_magnitude[i];
    }
    prev_bass /= (freq_bands[0].end - freq_bands[0].start);
    prev_bass = fminf(prev_bass / 50.0f, 1.0f);

    /* Kick strength: sudden increase in sub-bass */
    float32_t kick = fmaxf(0.0f, current_bass - prev_bass);

    return fminf(kick * 2.0f, 1.0f);
}

/* ============================================================================
 * PROCESSING PIPELINE
 * ============================================================================ */

/**
 * Apply Hann window to input samples for spectral analysis
 * Reduces spectral leakage from windowing
 */
static void Apply_Window(int16_t *pcm_samples)
{
    for (int i = 0; i < FFT_SIZE; i++) {
        /* Convert from 16-bit PCM to float (-1.0 to +1.0) */
        float32_t sample = (float32_t)pcm_samples[i] / 32768.0f;

        /* Apply Hann window */
        fft_input[i] = sample * hann_window[i];
    }
}

/**
 * Main processing function: FFT + feature extraction
 * Call this with each 512-sample audio frame
 */
void Audio_Analyzer_Process(int16_t *pcm_samples)
{
    if (pcm_samples == NULL) return;

    /* Step 1: Apply Hann window to input samples */
    Apply_Window(pcm_samples);

    /* Step 2: Compute FFT (real FFT, outputs complex interleaved) */
    /* Output: [Re0, Im0, Re1, Im1, Re2, Im2, ...] */
    arm_rfft_fast_f32(&fft_instance, fft_input, fft_output, 0);

    /* Step 3: Calculate magnitude spectrum from complex FFT output */
    /* magnitude[k] = sqrt(Re_k^2 + Im_k^2) */
    arm_cmplx_mag_f32(fft_output, magnitude, FFT_OUTPUT_SIZE);

    /* Step 4: Extract audio features for visualization */
    Extract_Features();
}

/**
 * Extract all audio features from magnitude spectrum
 */
static void Extract_Features(void)
{
    /* Calculate energy in each frequency band */
    for (int i = 0; i < 5; i++) {
        current_features.energy[i] = Calculate_Band_Energy(
            freq_bands[i].start,
            freq_bands[i].end,
            i  /* band index for smoothing */
        );
    }

    /* Calculate spectral centroid (brightness/warmth) */
    current_features.spectral_centroid = Calculate_Spectral_Centroid();

    /* Calculate spectral spread (complexity/richness) */
    current_features.spectral_spread = Calculate_Spectral_Spread();

    /* Detect onsets (beats/transients) */
    current_features.onset_strength = Detect_Onset();

    /* Detect bass kicks */
    current_features.bass_kick = Detect_Bass_Kick();

    /* Save current magnitude for next frame's onset detection */
    memcpy(prev_magnitude, magnitude, sizeof(magnitude));
}

/* ============================================================================
 * QUERY FUNCTIONS
 * ============================================================================ */

/**
 * Get the current extracted features
 * Call after Audio_Analyzer_Process()
 */
AudioFeatures_t* Audio_Analyzer_GetFeatures(void)
{
    return &current_features;
}

/**
 * Debug: Get raw magnitude spectrum
 * Useful for plotting or debugging FFT output
 */
float32_t* Audio_Analyzer_GetMagnitude(void)
{
    return magnitude;
}

/**
 * Debug: Get a specific frequency band energy
 */
float32_t Audio_Analyzer_GetBandEnergy(uint8_t band_index)
{
    if (band_index >= 5) return 0.0f;
    return current_features.energy[band_index];
}

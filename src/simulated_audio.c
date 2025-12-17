#include <stdio.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "simulated_audio.h"

/* ============================================================================
 * SYNTHETIC AUDIO GENERATION
 * ============================================================================ */

#define SAMPLE_RATE 16000
#define FFT_SIZE 512
#define NUM_SINE_WAVES 4

static SineGenerator_t sine_generators[NUM_SINE_WAVES] = {
    {100.0f,  0.4f, 0.0f},   /* Bass: 100 Hz - increased amplitude */
    {500.0f,  0.3f, 0.0f},   /* Mid: 500 Hz - increased amplitude */
    {2000.0f, 0.25f, 0.0f},  /* Treble: 2000 Hz - increased amplitude */
    {4000.0f, 0.15f, 0.0f},  /* High treble: 4000 Hz - NEW */
};


/**
 * Generate a block of synthetic audio samples
 * Combines multiple sine waves to simulate realistic audio
 */
void Generate_Synthetic_Audio(int16_t *output_buffer, uint32_t num_samples) {
    const float phase_increment_factor = 2.0f * 3.14159265358979f / SAMPLE_RATE;

    for (uint32_t i = 0; i < num_samples; i++) {
        float sample = 0.0f;

        /* Mix multiple sine waves */
        for (int j = 0; j < NUM_SINE_WAVES; j++) {
            SineGenerator_t *gen = &sine_generators[j];

            /* Generate sine wave sample */
            float sine_sample = sinf(gen->phase) * gen->amplitude;
            sample += sine_sample;

            /* Update phase for next sample */
            gen->phase += phase_increment_factor * gen->frequency;

            /* Wrap phase to prevent numerical overflow */
            if (gen->phase > 2.0f * 3.14159265358979f) {
                gen->phase -= 2.0f * 3.14159265358979f;
            }
        }

        /* Clamp to 16-bit range and convert to PCM */
        if (sample > 1.0f) sample = 1.0f;
        if (sample < -1.0f) sample = -1.0f;

        output_buffer[i] = (int16_t)(sample * 32767.0f);
    }
}

/**
 * Add noise to make the synthetic audio more realistic
 */
void Add_Noise(int16_t *buffer, uint32_t num_samples, float noise_level) {
    /* Simple pseudo-random noise using linear congruential generator */
    static uint32_t lfsr = 12345;

    for (uint32_t i = 0; i < num_samples; i++) {
        /* Generate pseudo-random number */
        lfsr = (lfsr * 1103515245 + 12345) & 0x7fffffff;
        float random = ((float)lfsr / (float)0x7fffffff) - 0.5f;

        /* Add noise */
        int16_t noise = (int16_t)(random * noise_level * 32767.0f);
        buffer[i] = (int16_t)((int32_t)buffer[i] + noise);

        /* Clamp to 16-bit range */
        if ((int32_t)buffer[i] > 32767) buffer[i] = 32767;
        if ((int32_t)buffer[i] < -32768) buffer[i] = -32768;
    }
}

/* ============================================================================
 * TEST HARNESS
 * ============================================================================ */

void Simulated_Audio_Test(void) {
    printf("\n\r");
    printf("========================================\n\r");
    printf("SIMULATED AUDIO TEST\n\r");
    printf("========================================\n\r\n\r");

    printf("This test generates synthetic audio without a microphone.\n\r");
    printf("You can use this to test your FFT and visualization pipeline.\n\r\n\r");

    printf("Audio content:\n\r");
    printf("  - 100 Hz sine wave (bass frequency)\n\r");
    printf("  - 500 Hz sine wave (mid frequency)\n\r");
    printf("  - 2000 Hz sine wave (treble frequency)\n\r");
    printf("  - Added noise for realism\n\r\n\r");

    /* Allocate buffers */
    int16_t *audio_buffer = malloc(FFT_SIZE * sizeof(int16_t));
    if (!audio_buffer) {
        printf("ERROR: Failed to allocate audio buffer!\n\r");
        return;
    }

    printf("Generating synthetic audio samples...\n\r");

    /* Generate multiple blocks of audio */
    for (int block = 0; block < 10; block++) {
        printf("[Block %d] Generating %d samples...\n\r", block, FFT_SIZE);

        /* Generate clean sine waves */
        Generate_Synthetic_Audio(audio_buffer, FFT_SIZE);

        /* Add noise (10% noise level) */
        Add_Noise(audio_buffer, FFT_SIZE, 0.1f);

        /* Print statistics */
        int16_t min = 32767, max = -32768;
        int32_t sum = 0;

        for (int i = 0; i < FFT_SIZE; i++) {
            if (audio_buffer[i] < min) min = audio_buffer[i];
            if (audio_buffer[i] > max) max = audio_buffer[i];
            sum += audio_buffer[i];
        }

        printf("  Min: %6d, Max: %6d, Avg: %6ld\n\r", min, max, sum / FFT_SIZE);

        /* In a real system, you would pass this to:
         * Audio_Analyzer_Process(audio_buffer);
         * AudioFeatures_t *features = Audio_Analyzer_GetFeatures();
         * Visualizer_Update(features);
         * Visualizer_Render();
         */
    }

    free(audio_buffer);

    printf("\n\r========================================\n\r");
    printf("Synthetic audio generation complete!\n\r");
    printf("========================================\n\r\n\r");

    printf("Next steps to integrate this:\n\r");
    printf("1. Replace the microphone initialization with this generator\n\r");
    printf("2. Call Generate_Synthetic_Audio() in your main loop\n\r");
    printf("3. Pass the buffer to Audio_Analyzer_Process()\n\r");
    printf("4. Display the features in Visualizer_Render()\n\r\n\r");
}

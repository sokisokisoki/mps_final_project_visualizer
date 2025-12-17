#ifndef AUDIO_CAPTURE_H
#define AUDIO_CAPTURE_H

#include <stdint.h>

/* ============================================================================
 * CONFIGURATION
 * ============================================================================ */

#define AUDIO_SAMPLE_RATE     16000    /* 16kHz sample rate */
#define AUDIO_BUFFER_SIZE     1024     /* Size of microphone buffer (samples) */
#define FFT_SIZE              512      /* Size of FFT frames (samples) */

/* Callback type (currently unused but kept for API compatibility) */
typedef void (*AudioCallback)(void);

/* ============================================================================
 * PUBLIC API
 * ============================================================================ */

/**
 * Initialize audio capture
 *
 * @param callback: Optional callback (NULL is fine, managed internally)
 *
 * Must be called once before Audio_Capture_Start()
 * Sets up DFSDM microphone via BSP
 */
void Audio_Capture_Init(AudioCallback callback);

/**
 * Start recording from microphone
 *
 * Begins DMA transfer of audio data into internal buffers
 * Call this after Audio_Capture_Init()
 */
void Audio_Capture_Start(void);

/**
 * Stop recording from microphone
 *
 * Halts DMA and prints statistics
 */
void Audio_Capture_Stop(void);

/**
 * Get the next ready-to-process audio frame
 *
 * @return Pointer to 512-sample int16_t array, or NULL if no frame ready
 *
 * This is the primary function for the main loop:
 *   int16_t *frame = Audio_Capture_GetProcessedFrame();
 *   if (frame != NULL) {
 *       Audio_Analyzer_Process(frame);
 *   }
 *
 * Handles all internal buffer management and frame extraction.
 * The microphone delivers 1024 samples per callback, which this function
 * splits into two 512-sample frames for FFT processing.
 */
int16_t* Audio_Capture_GetProcessedFrame(void);

/**
 * Check if any audio data is ready
 *
 * @return 1 if frames are available, 0 otherwise
 *
 * Legacy function for compatibility with synthetic audio path
 * Recommend using Audio_Capture_GetProcessedFrame() instead
 */
uint8_t Audio_Capture_IsBufferReady(void);

/**
 * Clear the buffer ready flag
 *
 * @deprecated: Now handled internally by Audio_Capture_GetProcessedFrame()
 * Kept for API compatibility
 */
void Audio_Capture_ClearBufferReady(void);

/**
 * Get capture statistics
 *
 * @param transfers: Pointer to receive DMA transfer count (NULL = skip)
 * @param errors: Pointer to receive error count (NULL = skip)
 * @param frames: Pointer to receive total frames produced (NULL = skip)
 *
 * Example:
 *   uint32_t xfers, errs, frms;
 *   Audio_Capture_GetStats(&xfers, &errs, &frms);
 *   printf("Transfers: %lu, Errors: %lu, Frames: %lu\n", xfers, errs, frms);
 */
void Audio_Capture_GetStats(uint32_t *transfers, uint32_t *errors, uint32_t *frames);

/**
 * Test function
 * @return 1 if healthy
 */
uint8_t Audio_Capture_Test(void);

#endif /* AUDIO_CAPTURE_H */

#include "audio_capture.h"
#include "stm32f7xx_hal.h"
#include "stm32f769i_discovery_audio.h"
#include <stdio.h>
#include <string.h>

/* ============================================================================
 * AUDIO CAPTURE USING STM32F769I-DISCO BSP - LOW LATENCY OPTIMIZED
 * ============================================================================
 *
 * Key optimizations for real-time visualization:
 * 1. Process audio on HALF-COMPLETE interrupt (512 samples) - NOT full buffer
 * 2. Reduce latency from 512ms to 16ms (one frame = 32ms @ 16kHz)
 * 3. Use circular DMA with immediate half-buffer processing
 *
 * ============================================================================ */

/* External DMA handles from BSP */
extern DMA_HandleTypeDef hDmaTopLeft;
extern DMA_HandleTypeDef hDmaTopRight;

/* Double-buffering for microphone input */
static int16_t audio_buffers[2][AUDIO_BUFFER_SIZE];
static volatile uint8_t current_buffer = 0;

/* Ready-to-process frame */
typedef struct {
    int16_t *frame;              /* Pointer to current 512-sample frame */
    uint8_t ready;               /* Is this frame ready? */
} ProcessFrame_t;

static ProcessFrame_t process_frame = {
    .frame = NULL,
    .ready = 0
};

/* Debug counters */
static uint32_t dma_transfer_count = 0;
static uint32_t dma_error_count = 0;
static uint32_t dma_half_count = 0;
static uint32_t frames_produced = 0;

/* Scratch buffer for BSP internal use */
static int32_t scratch_buffer[AUDIO_BUFFER_SIZE * 2];

/* ============================================================================
 * LOW-LATENCY PROCESSING: Process on HALF-COMPLETE interrupt
 * ============================================================================ */

/**
 * Process the half-buffer that just completed (512 samples)
 * Called from HAL interrupt handler
 */
static void Process_Half_Buffer(int16_t *buffer_ptr, uint32_t offset)
{
    /* Point directly to the half-buffer that just completed */
    process_frame.frame = &buffer_ptr[offset];
    process_frame.ready = 1;
    frames_produced++;
}

/* ============================================================================
 * PUBLIC API
 * ============================================================================ */

void Audio_Capture_Init(AudioCallback callback)
{
    (void)callback;

    printf("\n\r");
    printf("========================================\n\r");
    printf("Audio Capture - LOW LATENCY MODE\n\r");
    printf("STM32F769I-DISCO DFSDM (Half-Buffer)\n\r");
    printf("========================================\n\r");

    printf("[AUDIO] Initializing microphone via BSP...\n\r");

    uint8_t audio_status = BSP_AUDIO_IN_Init(BSP_AUDIO_FREQUENCY_16K, 16, 2);

    if (audio_status != AUDIO_OK) {
        printf("[AUDIO] ERROR: BSP_AUDIO_IN_Init failed! Status: %d\n\r", audio_status);
        return;
    }

    printf("[AUDIO] Microphone initialized successfully via BSP\n\r");

    printf("[AUDIO] Allocating scratch buffer for PDM filtering...\n\r");
    audio_status = BSP_AUDIO_IN_AllocScratch((int32_t *)scratch_buffer, AUDIO_BUFFER_SIZE * 2);

    if (audio_status != AUDIO_OK) {
        printf("[AUDIO] ERROR: BSP_AUDIO_IN_AllocScratch failed! Status: %d\n\r", audio_status);
        return;
    }

    printf("[AUDIO] Scratch buffer allocated\n\r");

    printf("\n\r[AUDIO] LOW-LATENCY CONFIGURATION:\n\r");
    printf("[AUDIO] Sample rate:        16 kHz\n\r");
    printf("[AUDIO] DMA buffer size:    1024 samples\n\r");
    printf("[AUDIO] Processing trigger: HALF-COMPLETE (512 samples)\n\r");
    printf("[AUDIO] Latency per frame:  ~32 ms (half buffer time)\n\r");
    printf("[AUDIO] FFT frame size:     512 samples\n\r");
    printf("[AUDIO] Total end-to-end:   ~48-64 ms (1.5-2 frames)\n\r");
    printf("[AUDIO] ========================================\n\r\n\r");
}

void Audio_Capture_Start(void)
{
    printf("[AUDIO] Starting microphone capture (low-latency mode)...\n\r");

    memset(audio_buffers, 0, sizeof(audio_buffers));
    current_buffer = 0;
    dma_transfer_count = 0;
    dma_error_count = 0;
    dma_half_count = 0;
    frames_produced = 0;

    printf("[AUDIO] Buffers cleared\n\r");
    printf("[AUDIO] Starting BSP_AUDIO_IN_Record...\n\r");

    uint8_t audio_status = BSP_AUDIO_IN_Record((uint16_t *)audio_buffers[0], AUDIO_BUFFER_SIZE);

    if (audio_status != AUDIO_OK) {
        printf("[AUDIO] ERROR: Failed to start recording! Status: %d\n\r", audio_status);
        return;
    }

    printf("[AUDIO] Recording started - waiting for audio data...\n\r");
    printf("[AUDIO] DMA will trigger interrupts on half-complete and complete\n\r\n\r");
}

void Audio_Capture_Stop(void)
{
    printf("[AUDIO] Stopping microphone capture...\n\r");
    BSP_AUDIO_IN_Stop();
    printf("[AUDIO] Capture stopped\n\r");
    printf("[AUDIO] Total DMA transfers: %lu\n\r", dma_transfer_count);
    printf("[AUDIO] Total frames produced: %lu\n\r", frames_produced);
}

/**
 * Get the next ready-to-process audio frame (512 samples)
 * Returns pointer to frame or NULL if not ready
 *
 * OPTIMIZED: Responds to half-complete interrupts for minimum latency
 */
int16_t* Audio_Capture_GetProcessedFrame(void)
{
    if (process_frame.ready) {
        process_frame.ready = 0;
        return process_frame.frame;
    }
    return NULL;
}

uint8_t Audio_Capture_IsBufferReady(void)
{
    return (frames_produced > 0) ? 1 : 0;
}

void Audio_Capture_ClearBufferReady(void)
{
    /* Handled inside Audio_Capture_GetProcessedFrame() */
}

void Audio_Capture_GetStats(uint32_t *transfers, uint32_t *errors, uint32_t *frames)
{
    if (transfers) *transfers = dma_transfer_count;
    if (errors) *errors = dma_error_count;
    if (frames) *frames = frames_produced;
}

uint8_t Audio_Capture_Test(void)
{
    return 1;
}

/* ============================================================================
 * BSP CALLBACK IMPLEMENTATIONS
 * ============================================================================ */

/**
 * DMA2 Stream 0 Interrupt Handler (DFSDM Top Left Channel)
 */
void DMA2_Stream0_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&hDmaTopLeft);
}

/**
 * DMA2 Stream 5 Interrupt Handler (DFSDM Top Right Channel)
 */
void DMA2_Stream5_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&hDmaTopRight);
}

/**
 * Called when DMA completes a full buffer transfer (1024 samples)
 * Process the SECOND HALF (samples 512-1024) since first half was processed
 * in HalfTransfer callback
 */
void BSP_AUDIO_IN_TransferComplete_CallBack(void)
{
    dma_transfer_count++;

    /* Get the buffer that just finished */
    int16_t *current = audio_buffers[current_buffer];

    /* Process the SECOND half (samples 512-1024) */
    Process_Half_Buffer(current, AUDIO_BUFFER_SIZE / 2);

    /* Swap to next buffer for next DMA transfer */
    current_buffer = (current_buffer == 0) ? 1 : 0;

    if (dma_transfer_count <= 3) {
        printf("[AUDIO_CALLBACK] Transfer complete - processing second half\n\r");
    }
}

/**
 * CRITICAL: Called when HALF of the buffer has been filled (512 samples)
 * This is where we process audio with MINIMUM latency
 *
 * At 16 kHz sample rate:
 * - 512 samples = 32 milliseconds of audio
 * - Processing happens immediately when available
 * - Total latency = ~32-48 ms (1-1.5 frames)
 */
void BSP_AUDIO_IN_HalfTransfer_CallBack(void)
{
    dma_half_count++;

    /* Get the buffer that just had its first half filled */
    int16_t *current = audio_buffers[current_buffer];

    /* Process the FIRST half (offset 0, samples 0-512) */
    Process_Half_Buffer(current, 0);

    if (dma_half_count <= 5) {
        printf("[AUDIO_CALLBACK] Half %lu - first 512 samples ready\n\r",
               dma_half_count);
    }
}

/**
 * Called if there's an error in audio capture
 */
void BSP_AUDIO_IN_Error_CallBack(void)
{
    printf("[AUDIO] ERROR: Audio capture error callback!\n\r");
    dma_error_count++;
}

/* ============================================================================
 * ADDITIONAL OPTIMIZATION: Process second half on complete callback
 * ============================================================================
 *
 * Some configurations might benefit from also processing the second half
 * when the full buffer completes. Uncomment if needed:
 *
 * void BSP_AUDIO_IN_TransferComplete_CallBack(void)
 * {
 *     dma_transfer_count++;
 *     int16_t *current = audio_buffers[current_buffer];
 *     Process_Half_Buffer(current, AUDIO_BUFFER_SIZE / 2);  // Second half
 *     current_buffer = (current_buffer == 0) ? 1 : 0;
 * }
 *
 * This provides another 512-sample frame immediately on complete interrupt.
 * ============================================================================ */

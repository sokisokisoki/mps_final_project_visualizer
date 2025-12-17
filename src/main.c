#include "init.h"
#include "audio_analyzer.h"
#include "visualizer.h"
#include "display_driver.h"
#include "audio_capture.h"
#include "simulated_audio.h"
#include <stdio.h>

#define USE_REAL_MIC 1

/* ============================================================================
 * PERFORMANCE TIMING & LATENCY ANALYSIS
 * ============================================================================ */

typedef struct {
    uint32_t audio_capture_time;
    uint32_t fft_analysis_time;
    uint32_t visualizer_update_time;
    uint32_t visualizer_render_time;
    uint32_t total_frame_time;

    /* NEW: End-to-end latency measurement */
    uint32_t min_frame_time;
    uint32_t max_frame_time;
    uint32_t avg_frame_time;
    uint32_t frame_time_sum;
    uint32_t frame_count_for_avg;
} FrameTiming_t;

static FrameTiming_t timing;

/**
 * Get current tick in microseconds
 */
static uint32_t Get_Tick_Microseconds(void)
{
    return HAL_GetTick() * 1000;
}

int main(void) {
    Sys_Init();

    printf("\n\r========================================\n\r");
    printf("Audio Visualization System\n\r");
    printf("LATENCY-OPTIMIZED MODE\n\r");
    printf("STM32F769I-DISCO\n\r");
    printf("========================================\n\r\n\r");

    /* ===== INITIALIZATION ===== */
    printf("[INIT] Initializing display...\n\r");
    Display_Init();

    printf("[INIT] Initializing FFT analyzer...\n\r");
    Audio_Analyzer_Init();

    printf("[INIT] Initializing visualizer...\n\r");
    Visualizer_Init();

    printf("[INIT] Testing visualizer...\n\r");
    Visualizer_Test_Ripples();

    HAL_Delay(500);

#if USE_REAL_MIC
    printf("[INIT] Initializing microphone (LOW-LATENCY mode)...\n\r");
    Audio_Capture_Init(NULL);
    printf("[INIT] Audio_Capture_Init() completed\n\r");

    Audio_Capture_Start();
    printf("[INIT] Audio_Capture_Start() completed\n\r");
    printf("[INIT] Microphone started - listening for real audio...\n\r");
#else
    printf("[INIT] Using synthetic audio (microphone disabled)...\n\r");
#endif

    HAL_Delay(1000);

    printf("[INIT] Initialization complete!\n\r");
    printf("[INIT] Starting audio visualization with LOW LATENCY...\n\r");
    printf("[INIT] Entering main loop...\n\r\n\r");

    /* ===== MAIN AUDIO PROCESSING LOOP ===== */
    uint32_t frame_count = 0;
    uint32_t last_stats_time = HAL_GetTick();
    uint32_t idle_loop_count = 0;

    /* Initialize latency tracking */
    timing.min_frame_time = 0xFFFFFFFF;
    timing.max_frame_time = 0;
    timing.frame_time_sum = 0;
    timing.frame_count_for_avg = 0;

    while(1) {
        idle_loop_count++;

#if USE_REAL_MIC
        /* ===== REAL MICROPHONE INPUT - LOW LATENCY ===== */
        int16_t *frame = Audio_Capture_GetProcessedFrame();

        if (frame != NULL) {
            uint32_t frame_start = Get_Tick_Microseconds();

            /* FFT Analysis */
            uint32_t fft_start = Get_Tick_Microseconds();
            Audio_Analyzer_Process(frame);
            uint32_t fft_end = Get_Tick_Microseconds();
            timing.fft_analysis_time = fft_end - fft_start;

            AudioFeatures_t *features = Audio_Analyzer_GetFeatures();

            /* Visualizer Update */
            uint32_t viz_update_start = Get_Tick_Microseconds();
            Visualizer_Update(features);
            uint32_t viz_update_end = Get_Tick_Microseconds();
            timing.visualizer_update_time = viz_update_end - viz_update_start;

            /* Visualizer Render */
            uint32_t viz_render_start = Get_Tick_Microseconds();
            Visualizer_Render();
            uint32_t viz_render_end = Get_Tick_Microseconds();
            timing.visualizer_render_time = viz_render_end - viz_render_start;

            uint32_t frame_end = Get_Tick_Microseconds();
            timing.total_frame_time = frame_end - frame_start;

            /* Track min/max frame times */
            if (timing.total_frame_time < timing.min_frame_time) {
                timing.min_frame_time = timing.total_frame_time;
            }
            if (timing.total_frame_time > timing.max_frame_time) {
                timing.max_frame_time = timing.total_frame_time;
            }
            timing.frame_time_sum += timing.total_frame_time;
            timing.frame_count_for_avg++;

            frame_count++;
            idle_loop_count = 0;  /* Reset idle counter since we got a frame */
        }

#else
        /* ===== SYNTHETIC AUDIO (FOR TESTING) ===== */
        static int16_t audio_buffer[AUDIO_BUFFER_SIZE];

        uint32_t frame_start = Get_Tick_Microseconds();

        Generate_Synthetic_Audio(audio_buffer, AUDIO_BUFFER_SIZE);
        Add_Noise(audio_buffer, AUDIO_BUFFER_SIZE, 0.1f);

        for (uint32_t offset = 0; offset < AUDIO_BUFFER_SIZE; offset += FFT_SIZE) {
            uint32_t fft_start = Get_Tick_Microseconds();
            Audio_Analyzer_Process(&audio_buffer[offset]);
            uint32_t fft_end = Get_Tick_Microseconds();
            timing.fft_analysis_time = fft_end - fft_start;

            AudioFeatures_t *features = Audio_Analyzer_GetFeatures();

            uint32_t viz_update_start = Get_Tick_Microseconds();
            Visualizer_Update(features);
            uint32_t viz_update_end = Get_Tick_Microseconds();
            timing.visualizer_update_time = viz_update_end - viz_update_start;

            uint32_t viz_render_start = Get_Tick_Microseconds();
            Visualizer_Render();
            uint32_t viz_render_end = Get_Tick_Microseconds();
            timing.visualizer_render_time = viz_render_end - viz_render_start;

            frame_count++;
        }

        uint32_t frame_end = Get_Tick_Microseconds();
        timing.total_frame_time = frame_end - frame_start;
        idle_loop_count = 0;
#endif

        /* ===== PERIODIC TIMING REPORT ===== */
        uint32_t current_time = HAL_GetTick();
        if (current_time - last_stats_time >= 2000) {  /* Report every 2 seconds */
            last_stats_time = current_time;

            AudioFeatures_t *features = Audio_Analyzer_GetFeatures();

            printf("\n\r");
            printf("========================================\n\r");
            printf("[TIMING @ %lu ms] Frame %lu\n\r", current_time, frame_count);
            printf("========================================\n\r");
            printf("LATENCY ANALYSIS:\n\r");
            printf("  Min frame time:    %6lu µs\n\r", timing.min_frame_time);
            printf("  Max frame time:    %6lu µs\n\r", timing.max_frame_time);
            if (timing.frame_count_for_avg > 0) {
                timing.avg_frame_time = timing.frame_time_sum / timing.frame_count_for_avg;
                printf("  Avg frame time:    %6lu µs\n\r", timing.avg_frame_time);
            }
            printf("\n\r");
            printf("PROCESSING BREAKDOWN (µs):\n\r");
            printf("  FFT Analysis:      %6lu µs\n\r", timing.fft_analysis_time);
            printf("  Visualizer Update: %6lu µs\n\r", timing.visualizer_update_time);
            printf("  Visualizer Render: %6lu µs (BOTTLENECK)\n\r", timing.visualizer_render_time);
            printf("  ════════════════════════════════════════════\n\r");
            printf("  TOTAL FRAME TIME:  %6lu µs\n\r", timing.total_frame_time);
            printf("  Target (30 FPS):   %6u µs (33333 µs)\n\r", 33333);

            if (timing.total_frame_time > 33333) {
                printf("  WARNING: OVER BUDGET! (%.1f%% of frame time)\n\r",
                       (double)timing.total_frame_time / 333.33);
            } else {
                printf("  OK: Within budget\n\r");
            }

            printf("\n\r");
            printf("ESTIMATED END-TO-END LATENCY:\n\r");
            printf("  Audio capture:     ~32 ms (half-buffer @ 16 kHz)\n\r");
            printf("  FFT processing:    %lu ms\n\r", timing.fft_analysis_time / 1000);
            printf("  Visualization:     %lu ms\n\r", (timing.visualizer_update_time + timing.visualizer_render_time) / 1000);
            printf("  TOTAL E2E:         ~48-64 ms\n\r");

            printf("\n\r");
            printf("AUDIO FEATURES:\n\r");
            printf("  Energy: [0]=%.2f [1]=%.2f [2]=%.2f [3]=%.2f [4]=%.2f\n\r",
                   (double)features->energy[0],
                   (double)features->energy[1],
                   (double)features->energy[2],
                   (double)features->energy[3],
                   (double)features->energy[4]);
            printf("  Centroid: %.3f, Spread: %.3f\n\r",
                   (double)features->spectral_centroid,
                   (double)features->spectral_spread);
            printf("  Onset: %.2f, Kick: %.2f\n\r",
                   (double)features->onset_strength,
                   (double)features->bass_kick);

#if USE_REAL_MIC
            uint32_t transfers, errors, frames_processed;
            Audio_Capture_GetStats(&transfers, &errors, &frames_processed);
            printf("\n\r");
            printf("AUDIO CAPTURE STATS:\n\r");
            printf("  DMA transfers: %lu\n\r", transfers);
            printf("  DMA errors:    %lu\n\r", errors);
            printf("  Frames:        %lu\n\r", frames_processed);
            printf("  Idle loops:    %lu\n\r", idle_loop_count);
#endif
            printf("========================================\n\r\n\r");
        }

        /* IMPORTANT: Small delay to prevent busy-waiting and allow interrupts */
        HAL_Delay(1);
    }

    return 0;
}

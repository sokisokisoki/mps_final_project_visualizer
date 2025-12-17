#ifndef VISUALIZER_H
#define VISUALIZER_H

#include "audio_analyzer.h"
#include "display_driver.h"
#include <stdint.h>

/* Particle for particle system */
//typedef struct {
//    float x, y;
//    float vx, vy;
//    float lifetime;
//    float max_lifetime;
//    uint8_t active;
//    Color_t color;
//} Particle_t;

/* Initialize visualizer */
void Visualizer_Init(void);

/* Update visualizer with new audio features */
void Visualizer_Update(AudioFeatures_t *features);

/* Render current frame to display */
void Visualizer_Render(void);

/* Main visualization loop (call from main) */
void Visualizer_Run(void);

void Visualizer_Test_Ripples(void);

#endif

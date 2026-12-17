#ifndef FILTERS_H
#define FILTERS_H

#include "bmp.h"

/* In-place filters */
void filter_grayscale(Image *img);
void filter_invert(Image *img);
void filter_brightness(Image *img, int delta);

/* Filters that need neighbouring pixels return a new image (NULL on error). */
Image *filter_blur(const Image *img);
Image *filter_edges(const Image *img);

/* Simple statistics */
typedef struct {
    double mean[3];          /* average R, G, B */
    uint8_t min_luma, max_luma;
    unsigned histogram[8];   /* brightness in 8 buckets of 32 levels */
} ImageStats;

void image_stats(const Image *img, ImageStats *out);

/* Draw a test pattern so the tool can be tried without any input file. */
void draw_test_pattern(Image *img);

#endif

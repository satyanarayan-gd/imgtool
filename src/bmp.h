#ifndef BMP_H
#define BMP_H

#include <stdint.h>

/* An image held in memory as 8-bit RGB pixels, top row first. */
typedef struct {
    int32_t width;
    int32_t height;
    uint8_t *data;   /* width * height * 3 bytes, order R, G, B */
} Image;

Image *image_create(int32_t width, int32_t height);
void   image_free(Image *img);

/* Load / save uncompressed 24-bit BMP files. Return NULL / -1 on error. */
Image *bmp_load(const char *path);
int    bmp_save(const char *path, const Image *img);

#endif

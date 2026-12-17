/*
 * filters.c - basic image processing on 8-bit RGB images.
 */
#include "filters.h"

#include <math.h>
#include <string.h>

static uint8_t clamp_u8(int v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }

/* Integer luma (ITU-R BT.601 weights): Y = 0.299 R + 0.587 G + 0.114 B */
static uint8_t luma(const uint8_t *p) { return (uint8_t)((77 * p[0] + 150 * p[1] + 29 * p[2]) >> 8); }

static size_t pixel_count(const Image *img) { return (size_t)img->width * img->height; }

void filter_grayscale(Image *img)
{
    for (size_t i = 0; i < pixel_count(img); i++) {
        uint8_t *p = img->data + i * 3;
        uint8_t y = luma(p);
        p[0] = p[1] = p[2] = y;
    }
}

void filter_invert(Image *img)
{
    size_t n = pixel_count(img) * 3;
    for (size_t i = 0; i < n; i++)
        img->data[i] = (uint8_t)(255 - img->data[i]);
}

void filter_brightness(Image *img, int delta)
{
    size_t n = pixel_count(img) * 3;
    for (size_t i = 0; i < n; i++)
        img->data[i] = clamp_u8(img->data[i] + delta);
}

/* Read a pixel channel, repeating the edge pixels outside the image. */
static int sample(const Image *img, int x, int y, int c)
{
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= img->width)  x = img->width - 1;
    if (y >= img->height) y = img->height - 1;
    return img->data[((size_t)y * img->width + x) * 3 + c];
}

/* 3x3 box blur: each output pixel is the average of its 9 neighbours. */
Image *filter_blur(const Image *img)
{
    Image *out = image_create(img->width, img->height);
    if (!out)
        return NULL;

    for (int y = 0; y < img->height; y++) {
        for (int x = 0; x < img->width; x++) {
            for (int c = 0; c < 3; c++) {
                int sum = 0;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++)
                        sum += sample(img, x + dx, y + dy, c);
                out->data[((size_t)y * img->width + x) * 3 + c] = (uint8_t)((sum + 4) / 9);
            }
        }
    }
    return out;
}

/* Sobel edge detection on the brightness of the image. */
Image *filter_edges(const Image *img)
{
    static const int gx[3][3] = { {-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1} };
    static const int gy[3][3] = { {-1, -2, -1}, {0, 0, 0}, {1, 2, 1} };

    Image *gray = image_create(img->width, img->height);
    Image *out  = image_create(img->width, img->height);
    if (!gray || !out) {
        image_free(gray);
        image_free(out);
        return NULL;
    }

    memcpy(gray->data, img->data, pixel_count(img) * 3);
    filter_grayscale(gray);

    for (int y = 0; y < img->height; y++) {
        for (int x = 0; x < img->width; x++) {
            int sx = 0, sy = 0;
            for (int ky = 0; ky < 3; ky++) {
                for (int kx = 0; kx < 3; kx++) {
                    int v = sample(gray, x + kx - 1, y + ky - 1, 0);
                    sx += gx[ky][kx] * v;
                    sy += gy[ky][kx] * v;
                }
            }
            uint8_t m = clamp_u8((int)lround(sqrt((double)sx * sx + (double)sy * sy)));
            uint8_t *p = out->data + ((size_t)y * img->width + x) * 3;
            p[0] = p[1] = p[2] = m;
        }
    }

    image_free(gray);
    return out;
}

void image_stats(const Image *img, ImageStats *out)
{
    unsigned long long sum[3] = {0, 0, 0};
    memset(out, 0, sizeof *out);
    out->min_luma = 255;

    for (size_t i = 0; i < pixel_count(img); i++) {
        const uint8_t *p = img->data + i * 3;
        uint8_t y = luma(p);
        for (int c = 0; c < 3; c++)
            sum[c] += p[c];
        if (y < out->min_luma) out->min_luma = y;
        if (y > out->max_luma) out->max_luma = y;
        out->histogram[y >> 5]++;
    }
    for (int c = 0; c < 3; c++)
        out->mean[c] = (double)sum[c] / (double)pixel_count(img);
}

void draw_test_pattern(Image *img)
{
    for (int y = 0; y < img->height; y++) {
        for (int x = 0; x < img->width; x++) {
            uint8_t *p = img->data + ((size_t)y * img->width + x) * 3;
            p[0] = (uint8_t)(255 * x / (img->width - 1 ? img->width - 1 : 1));
            p[1] = (uint8_t)(255 * y / (img->height - 1 ? img->height - 1 : 1));
            p[2] = 128;

            /* a white square in the middle and a dark circle on the right */
            int cx = img->width / 2, cy = img->height / 2, half = img->height / 6;
            if (x > cx - half && x < cx + half && y > cy - half && y < cy + half)
                p[0] = p[1] = p[2] = 255;

            int ox = img->width * 3 / 4, r = img->height / 5;
            if ((x - ox) * (x - ox) + (y - cy) * (y - cy) < r * r)
                p[0] = p[1] = p[2] = 20;
        }
    }
}

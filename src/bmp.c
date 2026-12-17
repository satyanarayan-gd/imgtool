/*
 * bmp.c - read and write uncompressed 24-bit BMP files.
 *
 * BMP details handled here:
 *   - 14-byte file header + 40-byte info header (BITMAPINFOHEADER)
 *   - little-endian fields, read byte by byte so the code is portable
 *   - each pixel row is padded to a multiple of 4 bytes
 *   - rows are stored bottom-up (positive height) or top-down (negative height)
 *   - pixels are stored as B, G, R on disk; converted to R, G, B in memory
 */
#include "bmp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILE_HEADER_SIZE 14
#define INFO_HEADER_SIZE 40
#define MAX_DIMENSION    16384

static uint32_t read_u32(const uint8_t *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }
static uint16_t read_u16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }

static void write_u32(uint8_t *p, uint32_t v)
{
    p[0] = v & 0xFF; p[1] = (v >> 8) & 0xFF; p[2] = (v >> 16) & 0xFF; p[3] = (v >> 24) & 0xFF;
}
static void write_u16(uint8_t *p, uint16_t v) { p[0] = v & 0xFF; p[1] = (v >> 8) & 0xFF; }

static size_t row_stride(int32_t width) { return ((size_t)width * 3 + 3) & ~(size_t)3; }

Image *image_create(int32_t width, int32_t height)
{
    if (width <= 0 || height <= 0 || width > MAX_DIMENSION || height > MAX_DIMENSION)
        return NULL;

    Image *img = malloc(sizeof *img);
    if (!img)
        return NULL;

    img->width = width;
    img->height = height;
    img->data = calloc((size_t)width * height * 3, 1);
    if (!img->data) {
        free(img);
        return NULL;
    }
    return img;
}

void image_free(Image *img)
{
    if (img) {
        free(img->data);
        free(img);
    }
}

Image *bmp_load(const char *path)
{
    uint8_t header[FILE_HEADER_SIZE + INFO_HEADER_SIZE];
    uint8_t *row = NULL;
    Image *img = NULL;
    FILE *f = fopen(path, "rb");

    if (!f) {
        perror(path);
        return NULL;
    }
    if (fread(header, 1, sizeof header, f) != sizeof header) {
        fprintf(stderr, "%s: file too short\n", path);
        goto fail;
    }
    if (header[0] != 'B' || header[1] != 'M') {
        fprintf(stderr, "%s: not a BMP file\n", path);
        goto fail;
    }

    uint32_t data_offset = read_u32(header + 10);
    int32_t  width       = (int32_t)read_u32(header + 18);
    int32_t  raw_height  = (int32_t)read_u32(header + 22);
    uint16_t bpp         = read_u16(header + 28);
    uint32_t compression = read_u32(header + 30);

    if (bpp != 24 || compression != 0) {
        fprintf(stderr, "%s: only uncompressed 24-bit BMP is supported (got %u-bit, compression %u)\n",
                path, bpp, compression);
        goto fail;
    }

    int top_down = raw_height < 0;
    int32_t height = top_down ? -raw_height : raw_height;

    img = image_create(width, height);
    if (!img) {
        fprintf(stderr, "%s: invalid size %dx%d\n", path, width, height);
        goto fail;
    }

    size_t stride = row_stride(width);
    row = malloc(stride);
    if (!row || fseek(f, (long)data_offset, SEEK_SET) != 0)
        goto fail;

    for (int32_t y = 0; y < height; y++) {
        if (fread(row, 1, stride, f) != stride) {
            fprintf(stderr, "%s: pixel data is truncated\n", path);
            goto fail;
        }
        int32_t dst_y = top_down ? y : height - 1 - y;
        uint8_t *dst = img->data + (size_t)dst_y * width * 3;
        for (int32_t x = 0; x < width; x++) {
            dst[x * 3 + 0] = row[x * 3 + 2];   /* R */
            dst[x * 3 + 1] = row[x * 3 + 1];   /* G */
            dst[x * 3 + 2] = row[x * 3 + 0];   /* B */
        }
    }

    free(row);
    fclose(f);
    return img;

fail:
    free(row);
    image_free(img);
    fclose(f);
    return NULL;
}

int bmp_save(const char *path, const Image *img)
{
    uint8_t header[FILE_HEADER_SIZE + INFO_HEADER_SIZE] = {0};
    size_t stride = row_stride(img->width);
    uint32_t image_size = (uint32_t)(stride * img->height);
    int ret = -1;

    header[0] = 'B';
    header[1] = 'M';
    write_u32(header + 2, (uint32_t)sizeof header + image_size);   /* file size */
    write_u32(header + 10, (uint32_t)sizeof header);               /* pixel data offset */
    write_u32(header + 14, INFO_HEADER_SIZE);
    write_u32(header + 18, (uint32_t)img->width);
    write_u32(header + 22, (uint32_t)img->height);                 /* positive = bottom-up */
    write_u16(header + 26, 1);                                     /* colour planes */
    write_u16(header + 28, 24);                                    /* bits per pixel */
    write_u32(header + 34, image_size);
    write_u32(header + 38, 2835);                                  /* 72 DPI */
    write_u32(header + 42, 2835);

    FILE *f = fopen(path, "wb");
    if (!f) {
        perror(path);
        return -1;
    }

    uint8_t *row = calloc(stride, 1);   /* padding bytes stay zero */
    if (!row)
        goto done;

    if (fwrite(header, 1, sizeof header, f) != sizeof header)
        goto done;

    for (int32_t y = img->height - 1; y >= 0; y--) {
        const uint8_t *src = img->data + (size_t)y * img->width * 3;
        for (int32_t x = 0; x < img->width; x++) {
            row[x * 3 + 0] = src[x * 3 + 2];
            row[x * 3 + 1] = src[x * 3 + 1];
            row[x * 3 + 2] = src[x * 3 + 0];
        }
        if (fwrite(row, 1, stride, f) != stride)
            goto done;
    }
    ret = 0;

done:
    free(row);
    if (fclose(f) != 0)
        ret = -1;
    if (ret != 0)
        fprintf(stderr, "%s: write failed\n", path);
    return ret;
}

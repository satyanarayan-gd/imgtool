/*
 * Unit tests for the BMP reader/writer and the filters.
 * Run with: make test
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/bmp.h"
#include "../src/filters.h"

static int failures = 0;

#define CHECK(cond)                                                      \
    do {                                                                 \
        if (!(cond)) {                                                   \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                  \
        }                                                                \
    } while (0)

static void set_px(Image *img, int x, int y, uint8_t r, uint8_t g, uint8_t b)
{
    uint8_t *p = img->data + ((size_t)y * img->width + x) * 3;
    p[0] = r; p[1] = g; p[2] = b;
}

static const uint8_t *px(const Image *img, int x, int y)
{
    return img->data + ((size_t)y * img->width + x) * 3;
}

/* Odd width (5) checks that row padding is written and read correctly. */
static void test_roundtrip(void)
{
    Image *img = image_create(5, 3);
    CHECK(img != NULL);
    for (int y = 0; y < 3; y++)
        for (int x = 0; x < 5; x++)
            set_px(img, x, y, (uint8_t)(x * 50), (uint8_t)(y * 100), (uint8_t)(x + y));

    CHECK(bmp_save("test_roundtrip.bmp", img) == 0);
    Image *back = bmp_load("test_roundtrip.bmp");
    CHECK(back != NULL);
    if (back) {
        CHECK(back->width == 5 && back->height == 3);
        CHECK(memcmp(back->data, img->data, 5 * 3 * 3) == 0);
    }
    image_free(back);
    image_free(img);
    remove("test_roundtrip.bmp");
}

static void test_invert_twice(void)
{
    Image *img = image_create(4, 4);
    draw_test_pattern(img);
    Image *copy = image_create(4, 4);
    memcpy(copy->data, img->data, 4 * 4 * 3);

    filter_invert(img);
    filter_invert(img);
    CHECK(memcmp(img->data, copy->data, 4 * 4 * 3) == 0);

    image_free(img);
    image_free(copy);
}

static void test_grayscale_and_brightness(void)
{
    Image *img = image_create(2, 1);
    set_px(img, 0, 0, 255, 0, 0);
    set_px(img, 1, 0, 250, 250, 250);

    filter_grayscale(img);
    CHECK(px(img, 0, 0)[0] == px(img, 0, 0)[1] && px(img, 0, 0)[1] == px(img, 0, 0)[2]);
    CHECK(px(img, 0, 0)[0] == 76);          /* 0.299 * 255, integer luma */

    filter_brightness(img, 20);
    CHECK(px(img, 1, 0)[0] == 255);         /* clamped, no overflow */
    filter_brightness(img, -300);
    CHECK(px(img, 0, 0)[0] == 0);           /* clamped, no underflow */

    image_free(img);
}

static void test_blur_flat_image(void)
{
    Image *img = image_create(6, 6);
    memset(img->data, 90, 6 * 6 * 3);
    Image *out = filter_blur(img);
    CHECK(out != NULL);
    if (out)
        for (int i = 0; i < 6 * 6 * 3; i++)
            CHECK(out->data[i] == 90);      /* blurring a flat colour changes nothing */
    image_free(out);
    image_free(img);
}

static void test_edges(void)
{
    /* left half black, right half white: edges only near the middle */
    Image *img = image_create(8, 4);
    for (int y = 0; y < 4; y++)
        for (int x = 0; x < 8; x++)
            set_px(img, x, y, x < 4 ? 0 : 255, x < 4 ? 0 : 255, x < 4 ? 0 : 255);

    Image *out = filter_edges(img);
    CHECK(out != NULL);
    if (out) {
        CHECK(px(out, 0, 1)[0] == 0);       /* flat area: no edge */
        CHECK(px(out, 7, 1)[0] == 0);
        CHECK(px(out, 3, 1)[0] == 255);     /* at the boundary: strong edge */
        CHECK(px(out, 4, 1)[0] == 255);
    }
    image_free(out);
    image_free(img);
}

static void test_bad_input(void)
{
    CHECK(image_create(0, 10) == NULL);
    CHECK(image_create(10, -1) == NULL);
    CHECK(bmp_load("does_not_exist.bmp") == NULL);

    FILE *f = fopen("test_not_bmp.bmp", "wb");
    fputs("this is not an image", f);
    fclose(f);
    CHECK(bmp_load("test_not_bmp.bmp") == NULL);
    remove("test_not_bmp.bmp");
}

int main(void)
{
    test_roundtrip();
    test_invert_twice();
    test_grayscale_and_brightness();
    test_blur_flat_image();
    test_edges();
    test_bad_input();

    if (failures == 0) {
        printf("All tests passed.\n");
        return EXIT_SUCCESS;
    }
    printf("%d check(s) failed.\n", failures);
    return EXIT_FAILURE;
}

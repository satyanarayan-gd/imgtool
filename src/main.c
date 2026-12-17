/*
 * imgtool - a small command-line image processing tool in C.
 *
 *   imgtool gen        <out.bmp> [width height]   create a test image
 *   imgtool info       <in.bmp>                   print size and brightness stats
 *   imgtool grayscale  <in.bmp> <out.bmp>
 *   imgtool invert     <in.bmp> <out.bmp>
 *   imgtool brightness <in.bmp> <out.bmp> <delta>  delta from -255 to 255
 *   imgtool blur       <in.bmp> <out.bmp>
 *   imgtool edges      <in.bmp> <out.bmp>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bmp.h"
#include "filters.h"

static void usage(const char *prog)
{
    fprintf(stderr,
            "Usage:\n"
            "  %s gen        <out.bmp> [width height]\n"
            "  %s info       <in.bmp>\n"
            "  %s grayscale  <in.bmp> <out.bmp>\n"
            "  %s invert     <in.bmp> <out.bmp>\n"
            "  %s brightness <in.bmp> <out.bmp> <delta>\n"
            "  %s blur       <in.bmp> <out.bmp>\n"
            "  %s edges      <in.bmp> <out.bmp>\n",
            prog, prog, prog, prog, prog, prog, prog);
}

static int cmd_gen(int argc, char **argv)
{
    int w = argc >= 5 ? atoi(argv[3]) : 320;
    int h = argc >= 5 ? atoi(argv[4]) : 240;
    Image *img = image_create(w, h);
    if (!img) {
        fprintf(stderr, "invalid size %dx%d\n", w, h);
        return EXIT_FAILURE;
    }
    draw_test_pattern(img);
    int ret = bmp_save(argv[2], img);
    image_free(img);
    if (ret == 0)
        printf("Created %s (%dx%d)\n", argv[2], w, h);
    return ret == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

static int cmd_info(const char *path)
{
    Image *img = bmp_load(path);
    if (!img)
        return EXIT_FAILURE;

    ImageStats s;
    image_stats(img, &s);

    printf("File       : %s\n", path);
    printf("Size       : %d x %d pixels\n", img->width, img->height);
    printf("Mean RGB   : %.1f, %.1f, %.1f\n", s.mean[0], s.mean[1], s.mean[2]);
    printf("Brightness : min %u, max %u\n", s.min_luma, s.max_luma);
    printf("Histogram  :\n");

    unsigned total = (unsigned)img->width * img->height;
    for (int i = 0; i < 8; i++) {
        int bar = (int)(40.0 * s.histogram[i] / total + 0.5);
        printf("  %3d-%3d  %6u  ", i * 32, i * 32 + 31, s.histogram[i]);
        for (int b = 0; b < bar; b++)
            putchar('#');
        putchar('\n');
    }

    image_free(img);
    return EXIT_SUCCESS;
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        usage(argv[0]);
        return EXIT_FAILURE;
    }

    const char *cmd = argv[1];
    if (strcmp(cmd, "gen") == 0)
        return cmd_gen(argc, argv);
    if (strcmp(cmd, "info") == 0)
        return cmd_info(argv[2]);

    if (argc < 4) {
        usage(argv[0]);
        return EXIT_FAILURE;
    }

    Image *img = bmp_load(argv[2]);
    if (!img)
        return EXIT_FAILURE;

    Image *result = img;   /* in-place filters keep the same image */

    if (strcmp(cmd, "grayscale") == 0) {
        filter_grayscale(img);
    } else if (strcmp(cmd, "invert") == 0) {
        filter_invert(img);
    } else if (strcmp(cmd, "brightness") == 0) {
        if (argc < 5) {
            usage(argv[0]);
            image_free(img);
            return EXIT_FAILURE;
        }
        filter_brightness(img, atoi(argv[4]));
    } else if (strcmp(cmd, "blur") == 0) {
        result = filter_blur(img);
    } else if (strcmp(cmd, "edges") == 0) {
        result = filter_edges(img);
    } else {
        fprintf(stderr, "Unknown command: %s\n", cmd);
        usage(argv[0]);
        image_free(img);
        return EXIT_FAILURE;
    }

    if (!result) {
        fprintf(stderr, "Out of memory\n");
        image_free(img);
        return EXIT_FAILURE;
    }

    int ret = bmp_save(argv[3], result);
    if (result != img)
        image_free(result);
    image_free(img);

    if (ret == 0)
        printf("%s: %s -> %s\n", cmd, argv[2], argv[3]);
    return ret == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

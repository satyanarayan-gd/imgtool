# imgtool

A small command-line image processing tool written in **C**, with no external libraries.
It reads and writes 24-bit BMP images and applies common filters.

![Filter results](docs/filters.png)

## Features

- BMP reader/writer written from scratch: file headers, little-endian fields,
  4-byte row padding, bottom-up and top-down row order, BGR to RGB conversion
- Filters: grayscale, invert, brightness, 3x3 blur, Sobel edge detection
- `info` command: image size, average colour, brightness range and a text histogram
- Input checks: wrong file type, unsupported format, truncated data, invalid sizes
- Unit tests (`make test`), including padding round-trip and edge-case checks

## Build and run (Linux)

```bash
sudo apt install build-essential
make            # builds ./imgtool
make test       # runs the unit tests
bash scripts/demo.sh
```

## Usage

```
./imgtool gen        <out.bmp> [width height]   create a test image
./imgtool info       <in.bmp>
./imgtool grayscale  <in.bmp> <out.bmp>
./imgtool invert     <in.bmp> <out.bmp>
./imgtool brightness <in.bmp> <out.bmp> <delta>
./imgtool blur       <in.bmp> <out.bmp>
./imgtool edges      <in.bmp> <out.bmp>
```

Example `info` output:

```
Size       : 320 x 240 pixels
Mean RGB   : 121.0, 126.8, 127.8
Brightness : min 14, max 255
Histogram  :
    0- 31    8333  ####
   32- 63    7308  ####
   64- 95   14015  #######
  ...
```

## Debugging and memory checks

The Makefile builds with `-g`:

```bash
gdb --args ./imgtool edges output/input.bmp output/edges.bmp
valgrind --leak-check=full ./imgtool blur output/input.bmp output/blur.bmp
```

## Project structure

```
src/bmp.c, bmp.h          BMP file reading and writing
src/filters.c, filters.h  image filters and statistics
src/main.c                command-line interface
tests/test_imgtool.c      unit tests
scripts/demo.sh           builds the tool and runs every filter
```

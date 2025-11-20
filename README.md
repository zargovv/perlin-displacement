Raster image displacement using perlin noise.

The `src/main.c` executable is a simple example using freetype2 and [perlin noise
implementation](https://github.com/czinn/perlin/blob/master/perlin.c) to displace rasterized glyphs.
[stb_image_write](https://github.com/nothings/stb/blob/master/stb_image_write.h) is used to produce
output png files.

## Build scripts

- `make main` - produce executable.
- `make output.gif` - produce gif file using **ffmpeg**.

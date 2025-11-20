#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>

#include <ft2build.h>
#include <freetype/freetype.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#include "perlin.h"

#ifndef TRANSPARENT_BG
#define TRANSPARENT_BG 0 // 1 for transparency, 0 for black background.
#endif // TRANSPARENT_BG

#ifndef URAND
#define URAND 0 // 1 for `/dev/urandom`, 0 for stdlib `rand` usage.
#endif // URAND

#define FONT_SIZE 150
#define FREQ 0.02
#define SCALE 5.
#define PERSISTANCE 1.
#define OCTAVES 4

#if URAND == 1
bool random_int(int* out) {
    FILE* f = fopen("/dev/urandom", "rb");
    if (f == NULL) return false;
    size_t nread = fread((void*)out, 1, sizeof(*out), f);
    if (nread != sizeof(*out)) {
        fclose(f);
        return false;
    }
    fclose(f);
    return true;
}
#else // URAND == 1
#include "time.h"

bool random_int(int* out) {
    srand(time(0));
    *out = rand();
    return true;
}
#endif

#if TRANSPARENT_BG == 1
__always_inline void put_pixel(void* output, size_t output_idx, uint8_t grayscale) {
    *(uint8_t*)((size_t)output + output_idx * 4 + 3) = grayscale;
}
#else // TRANSPARENT_BG == 1
__always_inline void put_pixel(void* output, size_t output_idx, uint8_t grayscale) {
    *(uint32_t*)((size_t)output + output_idx * 4) =
        grayscale | (grayscale << 16) | (grayscale << 8) | (0xff << 24);
}
#endif

void generate_frame(FT_GlyphSlot glyph, size_t idx, int seed) {
    // Extend the output buffer to fit displaced output.
    size_t output_width = SCALE * 2 + glyph->bitmap.width;
    size_t output_height = SCALE * 2 + glyph->bitmap.rows;

    size_t output_buf_size = output_width * output_height * 4;
    void* output_buf = malloc(output_width * output_height * 4);
    memset(output_buf, 255, output_buf_size);

    for (size_t y = 0; y < output_height; ++y) {
        for (size_t x = 0; x < output_width; ++x) {
            size_t output_idx = y * output_width + x;

            // noise :: [-1, 1].
            double noise = pnoise2d((double)x * FREQ, (double)y * FREQ, PERSISTANCE, OCTAVES, seed);

            // Displacement coordinates.
            unsigned int px = x + (SCALE * (noise / 2.)) - SCALE;
            unsigned int py = y + (SCALE * (noise / 2.)) - SCALE;

            if (px >= glyph->bitmap.width || py >= glyph->bitmap.rows) {
                // Placeholder for out-of-matrix displacement coordinates.
                put_pixel(output_buf, output_idx, 0x00);
                continue;
            }

            size_t pidx = py * glyph->bitmap.width + px;
            put_pixel(output_buf, output_idx, glyph->bitmap.buffer[pidx]);
        }
    }

    char path[256];
    snprintf(path, 256, "out/output-%zu.png", idx);
    if (!stbi_write_png(path, output_width, output_height, 4, output_buf, output_width * 4)) {
        fprintf(stderr, "failed to write '%s'\n", path);
    }

    free(output_buf);
}

int main(int argc, char** argv) {
    int ret = 0;
    FT_Library library = NULL;
    FT_Face face = NULL;

    if (argc < 2) {
        fprintf(stderr, "USAGE: %s <font filename>", argv[0]);
        ret = 1;
        goto cleanup;
    }

    char* font_filename = argv[1];

    FT_Error error = FT_Init_FreeType(&library);
    if (error != 0) {
        fprintf(stderr, "failed to init library: %d\n", error);
        ret = 1;
        goto cleanup;
    }

    error = FT_New_Face(library, font_filename, 0, &face);
    if (error != 0) {
        fprintf(stderr, "failed to open font '%s': %d\n", font_filename, error);
        ret = 1;
        goto cleanup;
    }

    error = FT_Set_Char_Size(
        face,
        0,
        FONT_SIZE << 6,
        0,
        96
    );
    if (error != 0) {
        fprintf(stderr, "failed to set char size: %d\n", error);
        ret = 1;
        goto cleanup;
    }

    FT_UInt glyph_index = FT_Get_Char_Index(face, '0');
    if (glyph_index == 0) {
        fprintf(stderr, "failed to get glyph index for '%c': %d\n", '0', error);
        ret = 1;
        goto cleanup;
    }

    error = FT_Load_Glyph(face, glyph_index, FT_LOAD_RENDER);
    if (error != 0) {
        fprintf(stderr, "failed to load glyph: %d\n", error);
        ret = 1;
        goto cleanup;
    }

    error = FT_Render_Glyph(face->glyph, FT_RENDER_MODE_NORMAL);
    if (error != 0) {
        fprintf(stderr, "failed to render glyph: %d\n", error);
        ret = 1;
        goto cleanup;
    }

    int base_seed;
    if (!random_int(&base_seed)) {
        fprintf(stderr, "failed to read random seed\n");
        ret = 1;
        goto cleanup;
    }

    for (size_t i = 0; i < 3; ++i) generate_frame(face->glyph, i, base_seed + i);

cleanup:
    if (face != NULL) FT_Done_Face(face);
    if (library != NULL) FT_Done_FreeType(library);
    return ret;
}

/***************************************************************************

    png2bdc.c

    Standalone PNG to BDC font converter.
    Based on the original MAME 0.136 png2bdc.c.

    Original copyright:
    Nicola Salmoria and the MAME Team.

    This version uses libpng and the standard C library only.

***************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>
#include <png.h>

#define MAX_CHARS           65536
#define CACHED_CHAR_SIZE    12
#define CACHED_HEADER_SIZE  16

typedef struct
{
    int width;
    int height;
    uint32_t *pixels;
} bitmap_t;

typedef struct
{
    int width;
    int xoffs, yoffs;
    int bmwidth, bmheight;
    bitmap_t *bitmap;
} render_font_char;

typedef struct
{
    int height;
    int yoffs;
    render_font_char chars[MAX_CHARS];
} render_font;


/***************************************************************************
    BITMAP MANAGEMENT
***************************************************************************/

static bitmap_t *bitmap_alloc(int width, int height)
{
    bitmap_t *bitmap;

    if (width <= 0 || height <= 0)
        return NULL;

    if ((size_t)width > SIZE_MAX / (size_t)height / sizeof(uint32_t))
        return NULL;

    bitmap = calloc(1, sizeof(*bitmap));
    if (!bitmap)
        return NULL;

    bitmap->pixels = calloc((size_t)width * height, sizeof(uint32_t));

    if (!bitmap->pixels)
    {
        free(bitmap);
        return NULL;
    }

    bitmap->width = width;
    bitmap->height = height;

    return bitmap;
}

static void bitmap_free(bitmap_t *bitmap)
{
    if (bitmap)
    {
        free(bitmap->pixels);
        free(bitmap);
    }
}

static uint32_t *bitmap_addr(bitmap_t *bitmap, int y, int x)
{
    return &bitmap->pixels[(size_t)y * bitmap->width + x];
}

static int pixel_is_set(bitmap_t *bitmap, int y, int x)
{
    return (*bitmap_addr(bitmap, y, x) & 0xffffff) == 0;
}


/***************************************************************************
    PNG LOADING
***************************************************************************/

static bitmap_t *load_png(const char *filename)
{
    FILE *file = NULL;
    png_structp png = NULL;
    png_infop info = NULL;
    png_bytep image = NULL;
    png_bytep *rows = NULL;
    bitmap_t *bitmap = NULL;

    png_uint_32 width, height;
    int bit_depth, color_type;
    int channels;
    png_size_t rowbytes;
    size_t y, x;

    file = fopen(filename, "rb");
    if (!file)
    {
        perror(filename);
        return NULL;
    }

    png = png_create_read_struct(PNG_LIBPNG_VER_STRING,
                                 NULL, NULL, NULL);
    if (!png)
        goto error;

    info = png_create_info_struct(png);
    if (!info)
        goto error;

    if (setjmp(png_jmpbuf(png)))
        goto error;

    png_init_io(png, file);
    png_read_info(png, info);

    width = png_get_image_width(png, info);
    height = png_get_image_height(png, info);
    bit_depth = png_get_bit_depth(png, info);
    color_type = png_get_color_type(png, info);

    if (!width || !height || width > INT_MAX || height > INT_MAX)
        goto error;

    /* Normalize PNG samples to 8-bit RGBA. */
    if (bit_depth == 16)
        png_set_strip_16(png);

    if (color_type == PNG_COLOR_TYPE_PALETTE)
        png_set_palette_to_rgb(png);

    if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8)
        png_set_expand_gray_1_2_4_to_8(png);

    if (png_get_valid(png, info, PNG_INFO_tRNS))
        png_set_tRNS_to_alpha(png);

    if (color_type == PNG_COLOR_TYPE_GRAY ||
        color_type == PNG_COLOR_TYPE_GRAY_ALPHA)
        png_set_gray_to_rgb(png);

    if (!(color_type & PNG_COLOR_MASK_ALPHA) &&
        !png_get_valid(png, info, PNG_INFO_tRNS))
        png_set_add_alpha(png, 0xff, PNG_FILLER_AFTER);

    png_set_interlace_handling(png);
    png_read_update_info(png, info);

    channels = png_get_channels(png, info);
    rowbytes = png_get_rowbytes(png, info);

    if (channels != 4 || rowbytes < (size_t)width * 4)
        goto error;

    if (rowbytes > SIZE_MAX / height ||
        height > SIZE_MAX / sizeof(*rows))
        goto error;

    image = malloc(rowbytes * height);
    rows = malloc((size_t)height * sizeof(*rows));
    bitmap = bitmap_alloc((int)width, (int)height);

    if (!image || !rows || !bitmap)
        goto error;

    for (y = 0; y < height; y++)
        rows[y] = image + y * rowbytes;

    png_read_image(png, rows);
    png_read_end(png, NULL);

    for (y = 0; y < height; y++)
    {
        for (x = 0; x < width; x++)
        {
            const png_bytep p = rows[y] + x * 4;

            *bitmap_addr(bitmap, (int)y, (int)x) =
                ((uint32_t)p[3] << 24) |
                ((uint32_t)p[0] << 16) |
                ((uint32_t)p[1] << 8) |
                (uint32_t)p[2];
        }
    }

    png_destroy_read_struct(&png, &info, NULL);
    fclose(file);
    free(image);
    free(rows);

    return bitmap;

error:
    fprintf(stderr, "Error reading PNG: %s\n", filename);

    if (png)
        png_destroy_read_struct(&png, &info, NULL);

    fclose(file);
    free(image);
    free(rows);
    bitmap_free(bitmap);

    return NULL;
}


/***************************************************************************
    BDC OUTPUT
***************************************************************************/

static void write_be16(uint8_t *p, int value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}

static void write_be32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

static int render_font_save_cached(render_font *font,
                                   const char *filename,
                                   uint32_t hash)
{
    FILE *file = NULL;
    uint8_t header[CACHED_HEADER_SIZE];
    uint8_t *chartable = NULL;
    uint8_t *tempbuffer = NULL;
    size_t tableindex = 0;
    int numchars = 0;
    int chnum;
    int result = 1;

    for (chnum = 0; chnum < MAX_CHARS; chnum++)
        if (font->chars[chnum].width > 0)
            numchars++;

    chartable = calloc((size_t)numchars, CACHED_CHAR_SIZE);
    tempbuffer = malloc(65536);

    if (!chartable || !tempbuffer)
        goto cleanup;

    file = fopen(filename, "wb");
    if (!file)
    {
        perror(filename);
        goto cleanup;
    }

    memcpy(header, "font", 4);
    write_be32(header + 4, hash);
    write_be16(header + 8, font->height);
    write_be16(header + 10, font->yoffs);
    write_be32(header + 12, (uint32_t)numchars);

    if (fwrite(header, 1, sizeof(header), file) != sizeof(header))
        goto cleanup;

    if (fwrite(chartable, CACHED_CHAR_SIZE,
               numchars, file) != (size_t)numchars)
        goto cleanup;

    for (chnum = 0; chnum < MAX_CHARS; chnum++)
    {
        render_font_char *ch = &font->chars[chnum];

        if (ch->width <= 0)
            continue;

        if (ch->bitmap)
        {
            uint8_t accum = 0;
            int accbit = 7;
            size_t count = 0;
            int x, y;

            for (y = 0; y < ch->bmheight; y++)
            {
                int desty = y + font->height + font->yoffs
                            - ch->yoffs - ch->bmheight;

                const uint32_t *src =
                    (desty >= 0 && desty < font->height)
                    ? bitmap_addr(ch->bitmap, desty, 0)
                    : NULL;

                for (x = 0; x < ch->bmwidth; x++)
                {
                    if (src && src[x] != 0)
                        accum |= (uint8_t)(1 << accbit);

                    if (accbit-- == 0)
                    {
                        tempbuffer[count++] = accum;
                        accum = 0;
                        accbit = 7;
                    }

                    if (count == 65536)
                    {
                        if (fwrite(tempbuffer, 1, count, file) != count)
                            goto cleanup;
                        count = 0;
                    }
                }
            }

            if (accbit != 7)
                tempbuffer[count++] = accum;

            if (fwrite(tempbuffer, 1, count, file) != count)
                goto cleanup;
        }

        {
            uint8_t *dest =
                chartable + tableindex++ * CACHED_CHAR_SIZE;

            write_be16(dest + 0, chnum);
            write_be16(dest + 2, ch->width);
            write_be16(dest + 4, ch->xoffs);
            write_be16(dest + 6, ch->yoffs);
            write_be16(dest + 8, ch->bmwidth);
            write_be16(dest + 10, ch->bmheight);
        }
    }

    if (fseek(file, CACHED_HEADER_SIZE, SEEK_SET) != 0)
        goto cleanup;

    if (fwrite(chartable, CACHED_CHAR_SIZE,
               numchars, file) != (size_t)numchars)
        goto cleanup;

    if (fclose(file) != 0)
    {
        file = NULL;
        goto cleanup;
    }

    file = NULL;
    result = 0;

cleanup:
    if (file)
        fclose(file);

    if (result)
    {
        fprintf(stderr, "Error writing BDC: %s\n", filename);
        remove(filename);
    }

    free(chartable);
    free(tempbuffer);

    return result;
}


/***************************************************************************
    BITMAP TO CHARACTERS
***************************************************************************/

static int bitmap_to_chars(bitmap_t *bitmap, render_font *font)
{
    int rowstart = 0;
    int x, y;

    while (rowstart < bitmap->height)
    {
        int rowend, baseline, colstart;
        int chstart;

        for (; rowstart < bitmap->height; rowstart++)
            if (pixel_is_set(bitmap, rowstart, 0))
                break;

        if (rowstart >= bitmap->height)
            break;

        for (rowend = rowstart + 1;
             rowend < bitmap->height; rowend++)
        {
            if (!pixel_is_set(bitmap, rowend, 0))
            {
                rowend--;
                break;
            }
        }

        if (rowend >= bitmap->height)
            rowend = bitmap->height - 1;

        if (rowend + 2 >= bitmap->height)
            return 1;

        for (baseline = rowstart; baseline <= rowend; baseline++)
            if (pixel_is_set(bitmap, baseline, 1))
                break;

        if (baseline > rowend)
        {
            fprintf(stderr, "No baseline found between rows %d-%d\n",
                    rowstart, rowend);
            return 1;
        }

        if (font->height == 0)
        {
            font->height = rowend - rowstart + 1;
            font->yoffs = baseline - rowend;
        }
        else
        {
            if (font->height != rowend - rowstart + 1 ||
                font->yoffs != baseline - rowend)
            {
                fprintf(stderr,
                        "Inconsistent font height or baseline\n");
                return 1;
            }
        }

        chstart = 0;

        if (rowstart + 3 >= bitmap->height || bitmap->width < 6)
            return 1;

        for (x = 0; x < 4; x++)
            for (y = 0; y < 4; y++)
                chstart = (chstart << 1) |
                    pixel_is_set(bitmap, rowstart + y, 2 + x);

        colstart = 0;

        while (colstart < bitmap->width)
        {
            render_font_char *ch;
            int colend;

            for (; colstart < bitmap->width; colstart++)
                if (pixel_is_set(bitmap, rowend + 2, colstart))
                    break;

            if (colstart >= bitmap->width)
                break;

            for (colend = colstart + 1;
                 colend < bitmap->width; colend++)
            {
                if (!pixel_is_set(bitmap, rowend + 2, colend))
                {
                    colend--;
                    break;
                }
            }

            if (colend >= bitmap->width)
                colend = bitmap->width - 1;

            if (chstart >= MAX_CHARS)
                return 1;

            ch = &font->chars[chstart];

            if (ch->width <= 0)
            {
                ch->bitmap = bitmap_alloc(
                    colend - colstart + 1, font->height);

                if (!ch->bitmap)
                    return 1;

                for (y = rowstart; y <= rowend; y++)
                    for (x = colstart; x <= colend; x++)
                        *bitmap_addr(ch->bitmap,
                                     y - rowstart,
                                     x - colstart) =
                            pixel_is_set(bitmap, y, x)
                            ? 0xffffffff : 0;

                ch->width = colend - colstart + 1;
                ch->xoffs = 0;
                ch->yoffs = font->yoffs;
                ch->bmwidth = ch->bitmap->width;
                ch->bmheight = ch->bitmap->height;
            }

            chstart++;
            colstart = colend + 1;
        }

        rowstart = rowend + 1;
    }

    return 0;
}


/***************************************************************************
    MAIN
***************************************************************************/

int main(int argc, char *argv[])
{
    const char *bdcname;
    render_font *font;
    int error = 0;
    int curarg;
    int i;

    if (argc < 3)
    {
        fprintf(stderr,
                "Usage: png2bdc <input.png> "
                "[<input2.png> ...] <output.bdc>\n");
        return 1;
    }

    bdcname = argv[argc - 1];

    font = calloc(1, sizeof(*font));
    if (!font)
        return 1;

    for (curarg = 1; curarg < argc - 1; curarg++)
    {
        bitmap_t *bitmap = load_png(argv[curarg]);

        if (!bitmap)
        {
            error = 1;
            break;
        }

        error = bitmap_to_chars(bitmap, font);
        bitmap_free(bitmap);

        if (error)
            break;
    }

    if (!error)
        error = render_font_save_cached(font, bdcname, 0);

    for (i = 0; i < MAX_CHARS; i++)
        bitmap_free(font->chars[i].bitmap);

    free(font);

    return error;
}

#include <assert.h>

#define PNTR_DISABLE_MATH
#define PNTR_ENABLE_DEFAULT_FONT
#define PNTR_IMPLEMENTATION
#include "pntr.h"

#define PNTR_BRUSH_IMPLEMENTATION
#include "../pntr_brush.h"

int main() {
    pntr_image* image = pntr_gen_image_color(320, 240, PNTR_WHITE);
    pntr_brush* brush = pntr_load_brush(image);
    pntr_font* font = pntr_load_font_default();
    pntr_image* gradient = pntr_gen_image_gradient(60, 60, PNTR_RED, PNTR_BLUE, PNTR_GREEN, PNTR_BLACK);

    brush->font = font;
    pntr_brush_font(brush, font);

    // Variables
    brush->fillStyle = PNTR_RED;
    pntr_brush_fill_style(brush, PNTR_BLUE);
    assert(brush->fillStyle.value == PNTR_BLUE.value);

    brush->strokeStyle = PNTR_PURPLE;
    pntr_brush_stroke_style(brush, PNTR_BLUE);
    assert(brush->strokeStyle.value == PNTR_BLUE.value);

    brush->lineWidth = 4;
    pntr_brush_stroke_style(brush, PNTR_BLUE);
    assert(brush->strokeStyle.value == PNTR_BLUE.value);

    pntr_brush_reset(brush);

    // pntr_brush_arc
    {
        brush->lineWidth = 4;
        pntr_brush_begin_path(brush);
        pntr_brush_arc(brush, 100, 100, 60, 0, 260, 360);
        pntr_brush_stroke_style(brush, PNTR_BROWN);
        pntr_brush_stroke(brush);
    }

    // pntr_brush_fill
    {
        pntr_brush_begin_path(brush);
        pntr_brush_move_to(brush, 50, 20);
        pntr_brush_line_to(brush, 20, 80);
        pntr_brush_line_to(brush, 80, 40);
        brush->fillStyle = PNTR_BLUE;
        pntr_brush_fill(brush);
    }

    brush->lineWidth = 8;
    pntr_brush_begin_path(brush);
    pntr_brush_move_to(brush, 100, 20);
    pntr_brush_line_to(brush, 150, 40);
    pntr_brush_line_to(brush, 100, 80);
    brush->strokeStyle = PNTR_RED;
    pntr_brush_stroke(brush);

    // Paths longer than PNTR_BRUSH_MAX_PATHS are truncated
    {
        pntr_brush_begin_path(brush);
        pntr_brush_move_to(brush, 10, 200);
        for (int i = 0; i < PNTR_BRUSH_MAX_PATHS * 2; i++) {
            pntr_brush_line_to(brush, 10 + i % 20, 200 + i % 30);
        }
        assert(brush->pathSize == PNTR_BRUSH_MAX_PATHS);
        pntr_brush_close_path(brush);
        assert(brush->pathSize == PNTR_BRUSH_MAX_PATHS);
        pntr_brush_fill(brush);
        pntr_brush_stroke(brush);
        pntr_brush_begin_path(brush);
    }

    // Functions do nothing when given a NULL brush
    {
        assert(pntr_load_brush(NULL) == NULL);
        pntr_unload_brush(NULL);
        pntr_brush_reset(NULL);
        pntr_brush_fill_rect(NULL, 0, 0, 10, 10);
        pntr_brush_stroke_rect(NULL, 0, 0, 10, 10);
        pntr_brush_clear_rect(NULL, 0, 0, 10, 10);
        pntr_brush_stroke_text(NULL, "pntr", 0, 0);
        pntr_brush_fill_text(NULL, "pntr", 0, 0);
        pntr_brush_draw_image(NULL, gradient, 0, 0);
        pntr_brush_begin_path(NULL);
        pntr_brush_move_to(NULL, 0, 0);
        pntr_brush_line_to(NULL, 10, 10);
        pntr_brush_arc(NULL, 10, 10, 5, 0, 90, 8);
        pntr_brush_rect(NULL, 0, 0, 10, 10);
        pntr_brush_close_path(NULL);
        pntr_brush_fill(NULL);
        pntr_brush_stroke(NULL);
        pntr_brush_save(NULL);
        pntr_brush_restore(NULL);
        pntr_brush_line_width(NULL, 2);
        pntr_brush_stroke_style(NULL, PNTR_RED);
        pntr_brush_fill_style(NULL, PNTR_RED);
        pntr_brush_font(NULL, font);
        assert(pntr_brush_measure_text(NULL, "pntr") == 0);
    }

    // pntr_brush_stroke() connects arcs to the current point
    {
        pntr_image* canvas = pntr_gen_image_color(30, 30, PNTR_WHITE);
        pntr_brush* strokeBrush = pntr_load_brush(canvas);

        pntr_brush_begin_path(strokeBrush);
        pntr_brush_move_to(strokeBrush, 2, 15);
        pntr_brush_arc(strokeBrush, 15, 15, 10, 0, 90, 8);
        pntr_brush_line_to(strokeBrush, 2, 25);
        pntr_brush_stroke(strokeBrush);

        // From the current point to the start of the arc
        assert(pntr_image_get_color(canvas, 10, 15).value == PNTR_BLACK.value);
        // From the end of the arc to the next line
        assert(pntr_image_get_color(canvas, 8, 25).value == PNTR_BLACK.value);

        pntr_unload_brush(strokeBrush);
        pntr_unload_image(canvas);
    }

    // pntr_brush_stroke() starts a path without a current point at its first point
    {
        pntr_image* canvas = pntr_gen_image_color(30, 30, PNTR_WHITE);
        pntr_brush* strokeBrush = pntr_load_brush(canvas);

        pntr_brush_begin_path(strokeBrush);
        pntr_brush_line_to(strokeBrush, 20, 5);
        pntr_brush_line_to(strokeBrush, 25, 5);
        pntr_brush_stroke(strokeBrush);
        assert(pntr_image_get_color(canvas, 22, 5).value == PNTR_BLACK.value);
        assert(pntr_image_get_color(canvas, 4, 1).value == PNTR_WHITE.value);

        pntr_unload_brush(strokeBrush);
        pntr_unload_image(canvas);
    }

    // pntr_brush_fill() fills each sub-path separately
    {
        pntr_image* canvas = pntr_gen_image_color(40, 20, PNTR_WHITE);
        pntr_brush* fillBrush = pntr_load_brush(canvas);
        pntr_brush_fill_style(fillBrush, PNTR_RED);

        pntr_brush_begin_path(fillBrush);
        pntr_brush_move_to(fillBrush, 1, 1);
        pntr_brush_line_to(fillBrush, 9, 1);
        pntr_brush_line_to(fillBrush, 1, 9);
        pntr_brush_move_to(fillBrush, 30, 1);
        pntr_brush_line_to(fillBrush, 38, 1);
        pntr_brush_line_to(fillBrush, 30, 9);
        pntr_brush_fill(fillBrush);
        assert(pntr_image_get_color(canvas, 3, 3).value == PNTR_RED.value);
        assert(pntr_image_get_color(canvas, 32, 3).value == PNTR_RED.value);
        assert(pntr_image_get_color(canvas, 20, 5).value == PNTR_WHITE.value);

        pntr_unload_brush(fillBrush);
        pntr_unload_image(canvas);
    }

    // pntr_brush_fill() includes arcs in the path
    {
        pntr_image* canvas = pntr_gen_image_color(20, 20, PNTR_WHITE);
        pntr_brush* fillBrush = pntr_load_brush(canvas);
        pntr_brush_fill_style(fillBrush, PNTR_RED);

        // A quarter circle wedge from the center
        pntr_brush_begin_path(fillBrush);
        pntr_brush_move_to(fillBrush, 2, 2);
        pntr_brush_arc(fillBrush, 2, 2, 15, 0, 90, 16);
        pntr_brush_fill(fillBrush);
        assert(pntr_image_get_color(canvas, 6, 6).value == PNTR_RED.value);
        assert(pntr_image_get_color(canvas, 16, 16).value == PNTR_WHITE.value);

        pntr_unload_brush(fillBrush);
        pntr_unload_image(canvas);
    }

    // pntr_brush_stroke_text() outlines the glyphs that pntr_brush_fill_text() fills
    {
        pntr_image* filled = pntr_gen_image_color(60, 20, PNTR_WHITE);
        pntr_image* stroked = pntr_gen_image_color(60, 20, PNTR_WHITE);
        pntr_brush* filledBrush = pntr_load_brush(filled);
        pntr_brush* strokedBrush = pntr_load_brush(stroked);
        pntr_brush_font(filledBrush, font);
        pntr_brush_font(strokedBrush, font);
        pntr_brush_stroke_style(strokedBrush, PNTR_RED);

        pntr_brush_fill_text(filledBrush, "pntr", 5, 5);
        pntr_brush_stroke_text(strokedBrush, "pntr", 5, 5);

        int outlinePixels = 0;
        for (int y = 0; y < filled->height; y++) {
            for (int x = 0; x < filled->width; x++) {
                bool isGlyph = pntr_image_get_color(filled, x, y).value == PNTR_BLACK.value;
                bool isOutline = pntr_image_get_color(stroked, x, y).value == PNTR_RED.value;

                // The outline surrounds the glyphs without covering them.
                assert(!(isGlyph && isOutline));
                if (isOutline) {
                    outlinePixels++;
                }
            }
        }
        assert(outlinePixels > 0);

        pntr_unload_brush(filledBrush);
        pntr_unload_brush(strokedBrush);
        pntr_unload_image(filled);
        pntr_unload_image(stroked);
    }

    // pntr_brush_clear_rect()
    {
        pntr_image* canvas = pntr_gen_image_color(20, 20, PNTR_RED);
        pntr_brush* clearBrush = pntr_load_brush(canvas);

        pntr_brush_clear_rect(clearBrush, 5, 5, 4, 4);
        assert(pntr_color_a(pntr_image_get_color(canvas, 5, 5)) == 0);
        assert(pntr_color_a(pntr_image_get_color(canvas, 8, 8)) == 0);
        assert(pntr_color_a(pntr_image_get_color(canvas, 4, 4)) == 255);
        assert(pntr_color_a(pntr_image_get_color(canvas, 9, 9)) == 255);

        // Clipped to the image bounds
        pntr_brush_clear_rect(clearBrush, -5, -5, 7, 7);
        assert(pntr_color_a(pntr_image_get_color(canvas, 0, 0)) == 0);
        assert(pntr_color_a(pntr_image_get_color(canvas, 1, 1)) == 0);
        assert(pntr_color_a(pntr_image_get_color(canvas, 2, 2)) == 255);
        pntr_brush_clear_rect(clearBrush, 18, 18, 10, 10);
        assert(pntr_color_a(pntr_image_get_color(canvas, 19, 19)) == 0);
        assert(pntr_color_a(pntr_image_get_color(canvas, 17, 17)) == 255);

        // Clears the whole image
        pntr_brush_clear_rect(clearBrush, 0, 0, 0, 0);
        assert(pntr_color_a(pntr_image_get_color(canvas, 10, 10)) == 0);

        pntr_unload_brush(clearBrush);
        pntr_unload_image(canvas);
    }

    // pntr_brush_save(), pntr_brush_restore()
    {
        pntr_brush_reset(brush);
        pntr_brush_stroke_style(brush, PNTR_RED);
        pntr_brush_save(brush);
        pntr_brush_stroke_style(brush, PNTR_BLUE);
        pntr_brush_restore(brush);
        assert(brush->strokeStyle.value == (PNTR_RED).value);

        // Nested saves restore in reverse order
        pntr_brush_line_width(brush, 1);
        pntr_brush_save(brush);
        pntr_brush_line_width(brush, 2);
        pntr_brush_fill_style(brush, PNTR_GREEN);
        pntr_brush_save(brush);
        pntr_brush_line_width(brush, 3);
        pntr_brush_fill_style(brush, PNTR_BLUE);
        pntr_brush_begin_path(brush);
        pntr_brush_move_to(brush, 1, 1);
        pntr_brush_restore(brush);
        assert(brush->lineWidth == 2);
        assert(brush->fillStyle.value == PNTR_GREEN.value);
        assert(brush->pathSize == 1);
        pntr_brush_restore(brush);
        assert(brush->lineWidth == 1);
        assert(brush->strokeStyle.value == PNTR_RED.value);

        // Restoring an empty stack does nothing
        pntr_brush_restore(brush);
        assert(brush->lineWidth == 1);

        // Unloading frees any states left on the stack
        pntr_brush_save(brush);
        pntr_brush_save(brush);
        pntr_brush_begin_path(brush);
    }

    // pntr_brush_draw_fill_text()
    {
        pntr_brush_fill_text(brush, "pntr_brush", 10, 10);
    }

    // pntr_brush_draw_image
    {
        pntr_brush_draw_image(brush, gradient, image->width - gradient->width - 10, 10);
    }

    pntr_save_image(image, "pntr_brush_test.png");

    pntr_unload_image(gradient);
    pntr_unload_image(image);
    pntr_unload_brush(brush);

    // Demo screenshot
    {
        pntr_image* image = pntr_gen_image_color(320, 160, PNTR_WHITE);
        pntr_brush* brush = pntr_load_brush(image);
        pntr_brush_font(brush, font);

        pntr_brush_begin_path(brush);
        brush->strokeStyle = PNTR_GREEN;  // This path is green.
        pntr_brush_move_to(brush, 0, 0);
        pntr_brush_line_to(brush, 130, 130);
        pntr_brush_line_to(brush, 200, 90);
        pntr_brush_stroke(brush);

        pntr_brush_begin_path(brush);
        brush->strokeStyle = PNTR_BLUE;  // This path is blue.
        pntr_brush_move_to(brush, 200, 50);
        pntr_brush_line_to(brush, 50, 120);
        pntr_brush_stroke(brush);

        pntr_brush_fill_style(brush, PNTR_RED);
        pntr_brush_fill_rect(brush, 30, 10, 30, 30);

        pntr_brush_begin_path(brush);
        brush->fillStyle = PNTR_BROWN;
        pntr_brush_move_to(brush, 230, 100);
        pntr_brush_arc(brush, 230, 100, 30, 70, 320, 500);
        pntr_brush_fill(brush);

        brush->fillStyle = PNTR_BLACK;
        pntr_brush_fill_text(brush, "Hello World!", 10, 50);

        pntr_save_image(image, "screenshot.png");

        pntr_unload_brush(brush);
        pntr_unload_image(image);
    }

    pntr_unload_font(font);

    return 0;
}

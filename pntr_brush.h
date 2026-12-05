/**********************************************************************************************
*
*   pntr_brush - Brush-like API for pntr, similar to something like Cairo or Skia.
*
*   Copyright 2023 Rob Loach (@RobLoach)
*
*   DEPENDENCIES:
*       pntr https://github.com/robloach/pntr
*
*   CONFIGURATION:
*       #define PNTR_BRUSH_MAX_PATHS 64
*           The maximum number of path actions (move_to, line_to, arc) in one path.
*
*   LICENSE: zlib/libpng
*
*       Copyright (c) 2023 Rob Loach (@RobLoach, https://robloach.net)
*
*       This software is provided "as-is", without any express or implied warranty. In no event
*       will the authors be held liable for any damages arising from the use of this software.
*
*       Permission is granted to anyone to use this software for any purpose, including commercial
*       applications, and to alter it and redistribute it freely, subject to the following restrictions:
*
*         1. The origin of this software must not be misrepresented; you must not claim that you
*         wrote the original software. If you use this software in a product, an acknowledgment
*         in the product documentation would be appreciated but is not required.
*
*         2. Altered source versions must be plainly marked as such, and must not be misrepresented
*         as being the original software.
*
*         3. This notice may not be removed or altered from any source distribution.
*
**********************************************************************************************/

#ifndef PNTR_BRUSH_H__
#define PNTR_BRUSH_H__

#ifdef __cplusplus
extern "C" {
#endif

#ifndef PNTR_BRUSH_API
    #define PNTR_BRUSH_API PNTR_API
#endif

#ifndef PNTR_BRUSH_MAX_PATHS
#define PNTR_BRUSH_MAX_PATHS 64
#endif

typedef enum pntr_brush_action_type {
    PNTR_BRUSH_ACTION_TYPE_MOVE_TO = 0,
    PNTR_BRUSH_ACTION_TYPE_LINE_TO,
    PNTR_BRUSH_ACTION_TYPE_ARC
} pntr_brush_action_type;

typedef struct pntr_brush_action {
    pntr_vector position;
    pntr_brush_action_type type;

    float radius;
    float startAngle;
    float endAngle;
    int segments;
} pntr_brush_action;

typedef struct pntr_brush {
    pntr_image* dst;
    pntr_color fillStyle;
    pntr_color strokeStyle;
    int lineWidth;
    pntr_brush_action path[PNTR_BRUSH_MAX_PATHS];
    int pathSize;
    void* saved;
    pntr_font* font;
} pntr_brush;

// Brush methods
PNTR_BRUSH_API pntr_brush* pntr_load_brush(pntr_image* dst);
PNTR_BRUSH_API void pntr_unload_brush(pntr_brush* brush);
PNTR_BRUSH_API void pntr_brush_reset(pntr_brush* brush);

// Drawing methods
PNTR_BRUSH_API void pntr_brush_fill_rect(pntr_brush* brush, int x, int y, int width, int height);
PNTR_BRUSH_API void pntr_brush_stroke_rect(pntr_brush* brush, int x, int y, int width, int height);
PNTR_BRUSH_API void pntr_brush_clear_rect(pntr_brush* brush, int x, int y, int width, int height);
PNTR_BRUSH_API void pntr_brush_stroke_text(pntr_brush* brush, const char* text, int posX, int posY);
PNTR_BRUSH_API void pntr_brush_fill_text(pntr_brush* brush, const char* text, int posX, int posY);
PNTR_BRUSH_API void pntr_brush_draw_image(pntr_brush* brush, pntr_image* image, int posX, int posY);
PNTR_BRUSH_API void pntr_brush_fill(pntr_brush* brush);
PNTR_BRUSH_API void pntr_brush_stroke(pntr_brush* brush);
PNTR_BRUSH_API void pntr_brush_arc(pntr_brush* brush, int centerX, int centerY, float radius, float startAngle, float endAngle, int segments);

// Path methods
PNTR_BRUSH_API void pntr_brush_begin_path(pntr_brush* brush);
PNTR_BRUSH_API void pntr_brush_move_to(pntr_brush* brush, int posX, int posY);
PNTR_BRUSH_API void pntr_brush_line_to(pntr_brush* brush, int posX, int posY);
PNTR_BRUSH_API void pntr_brush_rect(pntr_brush* brush, int x, int y, int width, int height);
PNTR_BRUSH_API void pntr_brush_close_path(pntr_brush* brush);
PNTR_BRUSH_API void pntr_brush_save(pntr_brush* brush);
PNTR_BRUSH_API void pntr_brush_restore(pntr_brush* brush);

// Property methods
PNTR_BRUSH_API void pntr_brush_line_width(pntr_brush* brush, int lineWidth);
PNTR_BRUSH_API void pntr_brush_stroke_style(pntr_brush* brush, pntr_color color);
PNTR_BRUSH_API void pntr_brush_fill_style(pntr_brush* brush, pntr_color color);
PNTR_BRUSH_API void pntr_brush_font(pntr_brush* brush, pntr_font* font);
PNTR_BRUSH_API int pntr_brush_measure_text(pntr_brush* brush, const char* text);

#ifdef __cplusplus
}
#endif

#endif  // PNTR_BRUSH_H__

#ifdef PNTR_BRUSH_IMPLEMENTATION
#ifndef PNTR_BRUSH_IMPLEMENTATION_ONCE
#define PNTR_BRUSH_IMPLEMENTATION_ONCE

#ifdef __cplusplus
extern "C" {
#endif

#ifndef PNTR_BRUSH_SINF
    #ifdef PNTR_SINF
        #define PNTR_BRUSH_SINF PNTR_SINF
    #else
        #include <math.h>
        #define PNTR_BRUSH_SINF sinf
    #endif
#endif

#ifndef PNTR_BRUSH_COSF
    #ifdef PNTR_COSF
        #define PNTR_BRUSH_COSF PNTR_COSF
    #else
        #include <math.h>
        #define PNTR_BRUSH_COSF cosf
    #endif
#endif

/**
 * A saved brush state, as a linked stack in pntr_brush.saved.
 */
typedef struct pntr_brush_state {
    pntr_color fillStyle;
    pntr_color strokeStyle;
    int lineWidth;
    pntr_font* font;
    struct pntr_brush_state* next;
} pntr_brush_state;

PNTR_BRUSH_API pntr_brush* pntr_load_brush(pntr_image* dst) {
    if (dst == NULL) {
        return NULL;
    }

    pntr_brush* brush = (pntr_brush*)pntr_load_memory(sizeof(pntr_brush));
    if (brush == NULL) {
        return NULL;
    }

    brush->dst = dst;
    brush->saved = NULL;
    brush->font = NULL;
    pntr_brush_reset(brush);

    return brush;
}

PNTR_BRUSH_API void pntr_unload_brush(pntr_brush* brush) {
    if (brush == NULL) {
        return;
    }

    while (brush->saved != NULL) {
        pntr_brush_state* state = (pntr_brush_state*)brush->saved;
        brush->saved = state->next;
        pntr_unload_memory(state);
    }

    pntr_unload_memory(brush);
}

PNTR_BRUSH_API void pntr_brush_reset(pntr_brush* brush) {
    if (brush == NULL) {
        return;
    }

    brush->fillStyle = PNTR_BLACK;
    brush->strokeStyle = PNTR_BLACK;
    brush->lineWidth = 1;
    brush->pathSize = 0;
}

PNTR_BRUSH_API void pntr_brush_fill_rect(pntr_brush* brush, int x, int y, int width, int height) {
    if (brush == NULL || brush->dst == NULL) {
        return;
    }

    pntr_draw_rectangle_fill(brush->dst, x, y, width, height, brush->fillStyle);
}

PNTR_BRUSH_API void pntr_brush_stroke_rect(pntr_brush* brush, int x, int y, int width, int height) {
    if (brush == NULL || brush->dst == NULL) {
        return;
    }

    pntr_draw_rectangle_thick(brush->dst, x, y, width, height, brush->lineWidth, brush->strokeStyle);
}

#ifndef PNTR_BRUSH_PIXEL
#define PNTR_BRUSH_PIXEL(image, x, y) image->data[(y) * (image->pitch >> 2) + (x)]
#endif

PNTR_BRUSH_API void pntr_brush_clear_rect(pntr_brush* brush, int posX, int posY, int width, int height) {
    if (brush == NULL || brush->dst == NULL) {
        return;
    }

    if (width == 0 && height == 0) {
        pntr_clear_background(brush->dst, PNTR_BLANK);
        return;
    }

    // Clip the rectangle to the destination image.
    int minX = posX < 0 ? 0 : posX;
    int minY = posY < 0 ? 0 : posY;
    int maxX = posX + width > brush->dst->width ? brush->dst->width : posX + width;
    int maxY = posY + height > brush->dst->height ? brush->dst->height : posY + height;

    for (int y = minY; y < maxY; y++) {
        for (int x = minX; x < maxX; x++) {
            PNTR_BRUSH_PIXEL(brush->dst, x, y) = PNTR_BLANK;
        }
    }
}

PNTR_BRUSH_API void pntr_brush_begin_path(pntr_brush* brush) {
    if (brush == NULL) {
        return;
    }

    brush->pathSize = 0;
}

/**
 * Appends an action to the brush's path, or returns NULL if the path is full.
 */
static pntr_brush_action* pntr_brush_add_action(pntr_brush* brush, pntr_brush_action_type type, int posX, int posY) {
    if (brush == NULL || brush->pathSize >= PNTR_BRUSH_MAX_PATHS) {
        return NULL;
    }

    pntr_brush_action* action = &brush->path[brush->pathSize++];
    action->type = type;
    action->position.x = posX;
    action->position.y = posY;
    action->radius = 0.0f;
    action->startAngle = 0.0f;
    action->endAngle = 0.0f;
    action->segments = 0;
    return action;
}

PNTR_BRUSH_API void pntr_brush_move_to(pntr_brush* brush, int posX, int posY) {
    pntr_brush_add_action(brush, PNTR_BRUSH_ACTION_TYPE_MOVE_TO, posX, posY);
}

PNTR_BRUSH_API void pntr_brush_line_to(pntr_brush* brush, int posX, int posY) {
    pntr_brush_add_action(brush, PNTR_BRUSH_ACTION_TYPE_LINE_TO, posX, posY);
}

PNTR_BRUSH_API void pntr_brush_arc(pntr_brush* brush, int centerX, int centerY, float radius, float startAngle, float endAngle, int segments) {
    pntr_brush_action* action = pntr_brush_add_action(brush, PNTR_BRUSH_ACTION_TYPE_ARC, centerX, centerY);
    if (action == NULL) {
        return;
    }

    action->radius = radius;
    action->startAngle = startAngle;
    action->endAngle = endAngle;
    action->segments = segments;
}

PNTR_BRUSH_API void pntr_brush_rect(pntr_brush* brush, int x, int y, int width, int height) {
    pntr_brush_move_to(brush, x, y);
    pntr_brush_line_to(brush, x + width, y);
    pntr_brush_line_to(brush, x + width, y + height);
    pntr_brush_line_to(brush, x, y + height);
    pntr_brush_line_to(brush, x, y);
}

/**
 * Gets the point at the given segment of an arc action, from 0 to its segments, in degrees.
 */
static pntr_vector pntr_brush_arc_point(const pntr_brush_action* action, int segment) {
    float degrees = action->startAngle + (action->endAngle - action->startAngle) * (float)segment / (float)action->segments;
    float radians = degrees * 0.017453293f;
    pntr_vector point;
    point.x = action->position.x + (int)(action->radius * PNTR_BRUSH_COSF(radians));
    point.y = action->position.y + (int)(action->radius * PNTR_BRUSH_SINF(radians));
    return point;
}

PNTR_BRUSH_API void pntr_brush_stroke(pntr_brush* brush) {
    if (brush == NULL || brush->dst == NULL) {
        return;
    }

    // The current point, which a path does not have until its first action.
    pntr_vector brushPosition = { 0, 0 };
    bool hasPosition = false;

    for (int i = 0; i < brush->pathSize; i++) {
        pntr_brush_action* action = &brush->path[i];
        switch (action->type) {
            case PNTR_BRUSH_ACTION_TYPE_MOVE_TO: {
                brushPosition = action->position;
                hasPosition = true;
            }
            break;
            case PNTR_BRUSH_ACTION_TYPE_LINE_TO: {
                if (hasPosition) {
                    pntr_draw_line_thick_vec(brush->dst, brushPosition, action->position, brush->lineWidth, brush->strokeStyle);
                }
                brushPosition = action->position;
                hasPosition = true;
            }
            break;
            case PNTR_BRUSH_ACTION_TYPE_ARC: {
                if (action->segments <= 0) {
                    break;
                }

                // Connect the current point to the start of the arc, then follow it to its end.
                pntr_vector arcPosition = pntr_brush_arc_point(action, 0);
                if (hasPosition) {
                    pntr_draw_line_thick_vec(brush->dst, brushPosition, arcPosition, brush->lineWidth, brush->strokeStyle);
                }
                for (int segment = 1; segment <= action->segments; segment++) {
                    brushPosition = pntr_brush_arc_point(action, segment);
                    pntr_draw_line_thick_vec(brush->dst, arcPosition, brushPosition, brush->lineWidth, brush->strokeStyle);
                    arcPosition = brushPosition;
                }
                hasPosition = true;
            }
            break;
        }
    }
}

PNTR_BRUSH_API void pntr_brush_fill(pntr_brush* brush) {
    if (brush == NULL || brush->dst == NULL || brush->pathSize <= 0) {
        return;
    }

    // Count the points needed, as each arc adds all of its segment points.
    int maxPoints = 0;
    for (int i = 0; i < brush->pathSize; i++) {
        if (brush->path[i].type == PNTR_BRUSH_ACTION_TYPE_ARC && brush->path[i].segments > 0) {
            maxPoints += brush->path[i].segments + 1;
        }
        else {
            maxPoints++;
        }
    }

    pntr_vector* points = (pntr_vector*)pntr_load_memory(sizeof(pntr_vector) * (size_t)maxPoints);
    if (points == NULL) {
        return;
    }

    int pointsSize = 0;
    for (int i = 0; i < brush->pathSize; i++) {
        pntr_brush_action* action = &brush->path[i];
        switch (action->type) {
            case PNTR_BRUSH_ACTION_TYPE_MOVE_TO: {
                // Each move starts a new sub-path, filled on its own.
                if (pointsSize >= 3) {
                    pntr_draw_polygon_fill(brush->dst, points, pointsSize, brush->fillStyle);
                }
                pointsSize = 0;
                points[pointsSize++] = action->position;
            }
            break;
            case PNTR_BRUSH_ACTION_TYPE_LINE_TO: {
                points[pointsSize++] = action->position;
            }
            break;
            case PNTR_BRUSH_ACTION_TYPE_ARC: {
                for (int segment = 0; action->segments > 0 && segment <= action->segments; segment++) {
                    points[pointsSize++] = pntr_brush_arc_point(action, segment);
                }
            }
            break;
        }
    }

    if (pointsSize >= 3) {
        pntr_draw_polygon_fill(brush->dst, points, pointsSize, brush->fillStyle);
    }

    pntr_unload_memory(points);
}

PNTR_BRUSH_API void pntr_brush_stroke_style(pntr_brush* brush, pntr_color color) {
    if (brush != NULL) {
        brush->strokeStyle = color;
    }
}

PNTR_BRUSH_API void pntr_brush_line_width(pntr_brush* brush, int lineWidth) {
    if (brush != NULL) {
        brush->lineWidth = lineWidth;
    }
}

PNTR_BRUSH_API void pntr_brush_close_path(pntr_brush* brush) {
    if (brush == NULL) {
        return;
    }

    // Find the most recent move to command
    for (int i = brush->pathSize - 1; i >= 0; i--) {
        if (brush->path[i].type == PNTR_BRUSH_ACTION_TYPE_MOVE_TO) {
            pntr_brush_line_to(brush, brush->path[i].position.x, brush->path[i].position.y);
            return;
        }
    }
}

PNTR_BRUSH_API void pntr_brush_draw_image(pntr_brush* brush, pntr_image* image, int posX, int posY) {
    if (brush == NULL || brush->dst == NULL) {
        return;
    }

    pntr_draw_image(brush->dst, image, posX, posY);
}

PNTR_BRUSH_API void pntr_brush_save(pntr_brush* brush) {
    if (brush == NULL) {
        return;
    }

    pntr_brush_state* state = (pntr_brush_state*)pntr_load_memory(sizeof(pntr_brush_state));
    if (state == NULL) {
        return;
    }

    state->fillStyle = brush->fillStyle;
    state->strokeStyle = brush->strokeStyle;
    state->lineWidth = brush->lineWidth;
    state->font = brush->font;
    state->next = (pntr_brush_state*)brush->saved;
    brush->saved = state;
}

PNTR_BRUSH_API void pntr_brush_restore(pntr_brush* brush) {
    if (brush == NULL || brush->saved == NULL) {
        return;
    }

    // The current path is not part of the saved state.
    pntr_brush_state* state = (pntr_brush_state*)brush->saved;
    brush->fillStyle = state->fillStyle;
    brush->strokeStyle = state->strokeStyle;
    brush->lineWidth = state->lineWidth;
    brush->font = state->font;
    brush->saved = state->next;
    pntr_unload_memory(state);
}

PNTR_BRUSH_API void pntr_brush_font(pntr_brush* brush, pntr_font* font) {
    if (brush != NULL && font != NULL) {
        brush->font = font;
    }
}

PNTR_BRUSH_API void pntr_brush_fill_text(pntr_brush* brush, const char* text, int posX, int posY) {
    if (brush == NULL) {
        return;
    }

    pntr_draw_text(brush->dst, brush->font, text, posX, posY, brush->fillStyle);
}

/**
 * Checks whether the given pixel of an image is visible, treating anything outside of it as empty.
 */
static bool pntr_brush_pixel_visible(pntr_image* image, int x, int y) {
    if (x < 0 || y < 0 || x >= image->width || y >= image->height) {
        return false;
    }

    return pntr_color_a(PNTR_BRUSH_PIXEL(image, x, y)) > 0;
}

PNTR_BRUSH_API void pntr_brush_stroke_text(pntr_brush* brush, const char* text, int posX, int posY) {
    if (brush == NULL || brush->dst == NULL || brush->font == NULL) {
        return;
    }

    pntr_image* glyphs = pntr_gen_image_text(brush->font, text, PNTR_WHITE, PNTR_BLANK);
    if (glyphs == NULL) {
        return;
    }

    // Outline the glyphs by painting every empty pixel within lineWidth of a glyph pixel.
    int lineWidth = brush->lineWidth < 1 ? 1 : brush->lineWidth;
    for (int y = -lineWidth; y < glyphs->height + lineWidth; y++) {
        for (int x = -lineWidth; x < glyphs->width + lineWidth; x++) {
            if (pntr_brush_pixel_visible(glyphs, x, y)) {
                continue;
            }

            bool outline = false;
            for (int offsetY = -lineWidth; offsetY <= lineWidth && !outline; offsetY++) {
                for (int offsetX = -lineWidth; offsetX <= lineWidth && !outline; offsetX++) {
                    outline = pntr_brush_pixel_visible(glyphs, x + offsetX, y + offsetY);
                }
            }

            if (outline) {
                pntr_draw_point(brush->dst, posX + x, posY + y, brush->strokeStyle);
            }
        }
    }

    pntr_unload_image(glyphs);
}

PNTR_BRUSH_API int pntr_brush_measure_text(pntr_brush* brush, const char* text) {
    if (brush == NULL) {
        return 0;
    }

    return pntr_measure_text(brush->font, text);
}

PNTR_BRUSH_API void pntr_brush_fill_style(pntr_brush* brush, pntr_color color) {
    if (brush != NULL) {
        brush->fillStyle = color;
    }
}

#ifdef __cplusplus
}
#endif

#endif  // PNTR_BRUSH_IMPLEMENTATION_ONCE
#endif  // PNTR_BRUSH_IMPLEMENTATION

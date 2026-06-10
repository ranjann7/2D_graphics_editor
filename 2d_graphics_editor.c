/*
 * 2D Graphics Editor - Single-file C implementation
 * Uses only standard C libraries: stdio.h, stdlib.h, string.h, math.h
 * Canvas: 80x24 characters. Empty '_' drawn pixels '*'.
 * Features: draw line, rectangle, circle, triangle; add/delete/modify objects;
 *           display picture; list objects; redraw on changes.
 *
 * Compile: gcc -o 2d_graphics_editor 2d_graphics_editor.c -lm
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define WIDTH 80
#define HEIGHT 24

#define EMPTY '_'
#define PIXEL '*'

/* Maximum number of stored objects */
#define MAX_OBJECTS 256

/* Canvas buffer */
char picture[HEIGHT][WIDTH];

/* Object types */
typedef enum {OT_LINE=1, OT_RECT, OT_CIRCLE, OT_TRIANGLE} ObjType;

/* Object structure storing coordinates for different types */
typedef struct {
    int id;         /* unique id */
    ObjType type;   /* type */
    union {
        struct { int x1,y1,x2,y2; } line;
        struct { int x1,y1,x2,y2; } rect; /* top-left and bottom-right */
        struct { int cx,cy,r; } circle;
        struct { int x1,y1,x2,y2,x3,y3; } tri;
    } data;
} Object;

/* Object storage */
Object objects[MAX_OBJECTS];
int objCount = 0;
int nextId = 1;

/* Function prototypes */
void clearPicture();
void displayPicture();
void setPixel(int x, int y);
void drawLineOnCanvas(int x1, int y1, int x2, int y2);
void drawRectangleOnCanvas(int x1, int y1, int x2, int y2);
void drawCircleOnCanvas(int cx, int cy, int r);
void drawTriangleOnCanvas(int x1,int y1,int x2,int y2,int x3,int y3);
int addObject(Object obj);
int deleteObject(int id);
int modifyObject(int id);
void redrawPicture();
void listObjects();

/* Utility: clamp and validate coordinates */
int inBounds(int x, int y) {
    return (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT);
}

/* clearPicture: fills entire canvas with EMPTY char */
void clearPicture() {
    for (int y = 0; y < HEIGHT; ++y) {
        for (int x = 0; x < WIDTH; ++x) {
            picture[y][x] = EMPTY;
        }
    }
}

/* displayPicture: prints canvas to stdout row by row */
void displayPicture() {
    for (int y = 0; y < HEIGHT; ++y) {
        for (int x = 0; x < WIDTH; ++x) {
            putchar(picture[y][x]);
        }
        putchar('\n');
    }
}

/* setPixel: safe pixel setter that checks canvas boundaries */
void setPixel(int x, int y) {
    if (inBounds(x,y)) picture[y][x] = PIXEL;
}

/* drawLineOnCanvas: implements Bresenham's line algorithm (integer) */
void drawLineOnCanvas(int x1, int y1, int x2, int y2) {
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = x1 < x2 ? 1 : -1;
    int sy = y1 < y2 ? 1 : -1;
    int err = dx - dy;

    while (1) {
        setPixel(x1, y1);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x1 += sx; }
        if (e2 < dx)  { err += dx; y1 += sy; }
    }
}

/* drawRectangleOnCanvas: draws four rectangle edges using lines */
void drawRectangleOnCanvas(int x1, int y1, int x2, int y2) {
    int left = x1 < x2 ? x1 : x2;
    int right = x1 < x2 ? x2 : x1;
    int top = y1 < y2 ? y1 : y2;
    int bottom = y1 < y2 ? y2 : y1;

    drawLineOnCanvas(left, top, right, top);
    drawLineOnCanvas(left, bottom, right, bottom);
    drawLineOnCanvas(left, top, left, bottom);
    drawLineOnCanvas(right, top, right, bottom);
}

/* drawCircleOnCanvas: Midpoint circle algorithm */
void drawCircleOnCanvas(int cx, int cy, int r) {
    if (r < 0) return;
    int x = 0;
    int y = r;
    int d = 1 - r;
    while (x <= y) {
        setPixel(cx + x, cy + y);
        setPixel(cx - x, cy + y);
        setPixel(cx + x, cy - y);
        setPixel(cx - x, cy - y);
        setPixel(cx + y, cy + x);
        setPixel(cx - y, cy + x);
        setPixel(cx + y, cy - x);
        setPixel(cx - y, cy - x);
        if (d < 0) {
            d += 2*x + 3;
        } else {
            d += 2*(x - y) + 5;
            y--;
        }
        x++;
    }
}

/* drawTriangleOnCanvas: draws triangle by connecting three points */
void drawTriangleOnCanvas(int x1,int y1,int x2,int y2,int x3,int y3) {
    drawLineOnCanvas(x1,y1,x2,y2);
    drawLineOnCanvas(x2,y2,x3,y3);
    drawLineOnCanvas(x3,y3,x1,y1);
}

/* addObject: append object to array and return assigned id; returns -1 if full */
int addObject(Object obj) {
    if (objCount >= MAX_OBJECTS) return -1;
    obj.id = nextId++;
    objects[objCount++] = obj;
    /* redraw canvas to include new object */
    redrawPicture();
    return obj.id;
}

/* deleteObject: remove object by id, shift array, redraw; returns 1 if found */
int deleteObject(int id) {
    int idx = -1;
    for (int i = 0; i < objCount; ++i) if (objects[i].id == id) { idx = i; break; }
    if (idx == -1) return 0;
    for (int i = idx; i + 1 < objCount; ++i) objects[i] = objects[i+1];
    objCount--;
    redrawPicture();
    return 1;
}

/* modifyObject: prompt user for new coords based on object type and update; returns 1 on success */
int modifyObject(int id) {
    for (int i = 0; i < objCount; ++i) {
        if (objects[i].id == id) {
            Object *o = &objects[i];
            printf("Modifying object id=%d type=%d\n", o->id, o->type);
            if (o->type == OT_LINE) {
                int x1,y1,x2,y2;
                printf("Enter new x1 y1 x2 y2: ");
                if (scanf("%d %d %d %d", &x1,&y1,&x2,&y2) != 4) { printf("Invalid input.\n"); return 0; }
                o->data.line.x1 = x1; o->data.line.y1 = y1; o->data.line.x2 = x2; o->data.line.y2 = y2;
            } else if (o->type == OT_RECT) {
                int x1,y1,x2,y2;
                printf("Enter new top-left x y and bottom-right x y: ");
                if (scanf("%d %d %d %d", &x1,&y1,&x2,&y2) != 4) { printf("Invalid input.\n"); return 0; }
                o->data.rect.x1 = x1; o->data.rect.y1 = y1; o->data.rect.x2 = x2; o->data.rect.y2 = y2;
            } else if (o->type == OT_CIRCLE) {
                int cx,cy,r;
                printf("Enter new center x y and radius: ");
                if (scanf("%d %d %d", &cx,&cy,&r) != 3) { printf("Invalid input.\n"); return 0; }
                o->data.circle.cx = cx; o->data.circle.cy = cy; o->data.circle.r = r;
            } else if (o->type == OT_TRIANGLE) {
                int x1,y1,x2,y2,x3,y3;
                printf("Enter new x1 y1 x2 y2 x3 y3: ");
                if (scanf("%d %d %d %d %d %d", &x1,&y1,&x2,&y2,&x3,&y3) != 6) { printf("Invalid input.\n"); return 0; }
                o->data.tri.x1 = x1; o->data.tri.y1 = y1;
                o->data.tri.x2 = x2; o->data.tri.y2 = y2;
                o->data.tri.x3 = x3; o->data.tri.y3 = y3;
            }
            redrawPicture();
            return 1;
        }
    }
    return 0;
}

/* redrawPicture: clears canvas and draws every stored object in order */
void redrawPicture() {
    clearPicture();
    for (int i = 0; i < objCount; ++i) {
        Object *o = &objects[i];
        switch (o->type) {
            case OT_LINE:
                drawLineOnCanvas(o->data.line.x1, o->data.line.y1, o->data.line.x2, o->data.line.y2);
                break;
            case OT_RECT:
                drawRectangleOnCanvas(o->data.rect.x1, o->data.rect.y1, o->data.rect.x2, o->data.rect.y2);
                break;
            case OT_CIRCLE:
                drawCircleOnCanvas(o->data.circle.cx, o->data.circle.cy, o->data.circle.r);
                break;
            case OT_TRIANGLE:
                drawTriangleOnCanvas(o->data.tri.x1,o->data.tri.y1,o->data.tri.x2,o->data.tri.y2,o->data.tri.x3,o->data.tri.y3);
                break;
            default:
                break;
        }
    }
}

/* listObjects: prints summary for all objects */
void listObjects() {
    if (objCount == 0) { printf("No objects stored.\n"); return; }
    for (int i = 0; i < objCount; ++i) {
        Object *o = &objects[i];
        printf("ID=%d ", o->id);
        if (o->type == OT_LINE) {
            printf("LINE (%d,%d)-(%d,%d)\n", o->data.line.x1,o->data.line.y1,o->data.line.x2,o->data.line.y2);
        } else if (o->type == OT_RECT) {
            printf("RECT TL(%d,%d) BR(%d,%d)\n", o->data.rect.x1,o->data.rect.y1,o->data.rect.x2,o->data.rect.y2);
        } else if (o->type == OT_CIRCLE) {
            printf("CIRCLE center=(%d,%d) r=%d\n", o->data.circle.cx,o->data.circle.cy,o->data.circle.r);
        } else if (o->type == OT_TRIANGLE) {
            printf("TRI (%d,%d) (%d,%d) (%d,%d)\n", o->data.tri.x1,o->data.tri.y1,o->data.tri.x2,o->data.tri.y2,o->data.tri.x3,o->data.tri.y3);
        }
    }
}

/* Helper: safe integer read; returns 1 if successful */
int readInts(int expected, int *out) {
    for (int i = 0; i < expected; ++i) {
        if (scanf("%d", &out[i]) != 1) {
            /* clear rest of line */
            int c; while ((c = getchar()) != '\n' && c != EOF) ;
            return 0;
        }
    }
    return 1;
}

/* main: user menu loop */
int main() {
    clearPicture();
    printf("2D Graphics Editor - C Mini Project\n");
    printf("Canvas: %d x %d (x:0..%d, y:0..%d)\n", WIDTH, HEIGHT, WIDTH-1, HEIGHT-1);

    while (1) {
        printf("\nMenu:\n");
        printf("1. Draw Line\n");
        printf("2. Draw Rectangle\n");
        printf("3. Draw Circle\n");
        printf("4. Draw Triangle\n");
        printf("5. Display Picture\n");
        printf("6. Delete Object\n");
        printf("7. Modify Object\n");
        printf("8. List All Objects\n");
        printf("0. Exit\n");
        printf("Enter choice: ");

        int choice;
        if (scanf("%d", &choice) != 1) {
            printf("Invalid input.\n");
            int c; while ((c = getchar()) != '\n' && c != EOF) ;
            continue;
        }

        if (choice == 0) {
            printf("Exiting.\n");
            break;
        }

        if (choice == 1) {
            int vals[4];
            printf("Enter x1 y1 x2 y2: ");
            if (!readInts(4, vals)) { printf("Bad input.\n"); continue; }
            Object o = {0}; o.type = OT_LINE; o.data.line.x1 = vals[0]; o.data.line.y1 = vals[1]; o.data.line.x2 = vals[2]; o.data.line.y2 = vals[3];
            int id = addObject(o);
            if (id < 0) printf("Object storage full.\n"); else printf("Added line with ID=%d\n", id);
        }
        else if (choice == 2) {
            int vals[4];
            printf("Enter top-left x y and bottom-right x y: ");
            if (!readInts(4, vals)) { printf("Bad input.\n"); continue; }
            Object o = {0}; o.type = OT_RECT; o.data.rect.x1 = vals[0]; o.data.rect.y1 = vals[1]; o.data.rect.x2 = vals[2]; o.data.rect.y2 = vals[3];
            int id = addObject(o);
            if (id < 0) printf("Object storage full.\n"); else printf("Added rectangle with ID=%d\n", id);
        }
        else if (choice == 3) {
            int vals[3];
            printf("Enter center x y and radius: ");
            if (!readInts(3, vals)) { printf("Bad input.\n"); continue; }
            if (vals[2] < 0) { printf("Radius must be >= 0.\n"); continue; }
            Object o = {0}; o.type = OT_CIRCLE; o.data.circle.cx = vals[0]; o.data.circle.cy = vals[1]; o.data.circle.r = vals[2];
            int id = addObject(o);
            if (id < 0) printf("Object storage full.\n"); else printf("Added circle with ID=%d\n", id);
        }
        else if (choice == 4) {
            int vals[6];
            printf("Enter x1 y1 x2 y2 x3 y3: ");
            if (!readInts(6, vals)) { printf("Bad input.\n"); continue; }
            Object o = {0}; o.type = OT_TRIANGLE;
            o.data.tri.x1 = vals[0]; o.data.tri.y1 = vals[1];
            o.data.tri.x2 = vals[2]; o.data.tri.y2 = vals[3];
            o.data.tri.x3 = vals[4]; o.data.tri.y3 = vals[5];
            int id = addObject(o);
            if (id < 0) printf("Object storage full.\n"); else printf("Added triangle with ID=%d\n", id);
        }
        else if (choice == 5) {
            printf("Picture:\n");
            displayPicture();
        }
        else if (choice == 6) {
            int id;
            printf("Enter object ID to delete: ");
            if (scanf("%d", &id) != 1) { printf("Bad input.\n"); int c; while ((c=getchar())!='\n' && c!=EOF); continue; }
            if (deleteObject(id)) printf("Deleted object %d\n", id); else printf("Object %d not found.\n", id);
        }
        else if (choice == 7) {
            int id;
            printf("Enter object ID to modify: ");
            if (scanf("%d", &id) != 1) { printf("Bad input.\n"); int c; while ((c=getchar())!='\n' && c!=EOF); continue; }
            if (!modifyObject(id)) printf("Modify failed (invalid id or input).\n"); else printf("Modified object %d\n", id);
        }
        else if (choice == 8) {
            listObjects();
        }
        else {
            printf("Invalid choice.\n");
        }
    }

    return 0;
}

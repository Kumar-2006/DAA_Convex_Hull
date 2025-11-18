// convex_hull_sdl_final_label.c
// Compile: gcc convex_hull_sdl_final_label.c -lSDL2 -lSDL2_ttf -lm -o convex_hull_anim
// Run in MSYS2 UCRT64 shell (make sure SDL2 and SDL2_ttf are installed).

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#define WIDTH 900
#define HEIGHT 700
#define GRID_SPACING 50
#define POINT_RADIUS 6
#define AUTO_DELAY_MS 450

typedef struct { float x, y; } Point;
Point p0;

void swapP(Point *a, Point *b){ Point t=*a; *a=*b; *b=t; }

int orientation(const Point a, const Point b, const Point c) {
    float v = (b.x - a.x)*(c.y - a.y) - (b.y - a.y)*(c.x - a.x);
    if (fabs(v) < 1e-6f) return 0;
    return (v > 0) ? 1 : 2;
}

float distSq(Point a, Point b){
    float dx=a.x-b.x, dy=a.y-b.y; return dx*dx + dy*dy;
}

int compare_angle(const void *pa, const void *pb) {
    Point *a = (Point*)pa; Point *b = (Point*)pb;
    int o = orientation(p0, *a, *b);
    if (o == 0) return (distSq(p0, *a) < distSq(p0, *b)) ? -1 : 1;
    return (o == 1) ? -1 : 1;
}

// scanline fill
void fillPolygon(SDL_Renderer *r, Point *pts, int n) {
    if (n < 3) return;
    int yMin = HEIGHT, yMax = 0;
    for (int i = 0; i < n; ++i) {
        if (pts[i].y < yMin) yMin = (int)ceilf(pts[i].y);
        if (pts[i].y > yMax) yMax = (int)floorf(pts[i].y);
    }
    if (yMin < 0) yMin = 0;
    if (yMax >= HEIGHT) yMax = HEIGHT - 1;
    for (int y = yMin; y <= yMax; ++y) {
        float interX[256]; int ic = 0;
        for (int i = 0; i < n; ++i) {
            Point p1 = pts[i], p2 = pts[(i+1)%n];
            if ((p1.y <= y && p2.y > y) || (p2.y <= y && p1.y > y)) {
                float x = p1.x + (y - p1.y) * (p2.x - p1.x) / (p2.y - p1.y);
                interX[ic++] = x;
            }
        }
        for (int i=0;i<ic-1;i++) for (int j=i+1;j<ic;j++) if (interX[i] > interX[j]) {
            float t = interX[i]; interX[i] = interX[j]; interX[j] = t;
        }
        for (int i = 0; i+1 < ic; i += 2) {
            int x1 = (int)ceilf(interX[i]), x2 = (int)floorf(interX[i+1]);
            if (x2 >= x1) SDL_RenderDrawLine(r, x1, y, x2, y);
        }
    }
}

void drawCircleFilled(SDL_Renderer *r, int cx, int cy, int rr) {
    for (int dx = -rr; dx <= rr; dx++) {
        int h = (int)floor(sqrtf((float)(rr*rr - dx*dx)));
        for (int dy = -h; dy <= h; dy++) SDL_RenderDrawPoint(r, cx+dx, cy+dy);
    }
}

// simple fallback label (if TTF not available) draws a small white rect and text-approx
void drawLabelFallback(SDL_Renderer *r, int x, int y, const char *s) {
    SDL_Rect bg = { x-6, y-18, 40, 16 };
    SDL_SetRenderDrawColor(r, 0,0,0,200);
    SDL_RenderFillRect(r, &bg);
    SDL_SetRenderDrawColor(r, 255,255,255,255);
    // small blocks to hint characters
    int px = x - 4;
    for (int i=0; s[i]; ++i) {
        SDL_Rect b = { px, y-14, 3, 8 };
        SDL_RenderFillRect(r, &b);
        px += 8;
    }
}

// Convex hull (Graham scan) but returns hull points in order
int convexHull(Point *p, int n, Point *hull) {
    if (n <= 0) return 0;
    int min = 0;
    for (int i=1;i<n;i++) if (p[i].y < p[min].y || (p[i].y==p[min].y && p[i].x < p[min].x)) min = i;
    swapP(&p[0], &p[min]);
    p0 = p[0];
    if (n > 1) qsort(&p[1], n-1, sizeof(Point), compare_angle);

    // remove collinear closer points
    int m = 1;
    for (int i=1;i<n;i++) {
        while (i < n-1 && orientation(p0, p[i], p[i+1]) == 0) i++;
        p[m++] = p[i];
    }
    if (m < 3) {
        for (int i=0;i<m;i++) hull[i] = p[i];
        return m;
    }

    int top = 2;
    hull[0] = p[0]; hull[1] = p[1]; hull[2] = p[2];
    for (int i=3;i<m;i++) {
        while (orientation(hull[top-1], hull[top], p[i]) != 1) top--;
        hull[++top] = p[i];
    }
    return top+1;
}

// ---- animation helpers (same approach as earlier) ----
typedef enum { STATE_INIT, STATE_BUILDING, STATE_DONE } AnimState;
typedef struct {
    Point *input; int n;
    Point *sorted; int m;
    Point *stack; int top;
    int idx;
    AnimState state;
    int lastAction; // 0 none, 1 pop, 2 push
    int lastIndex;  // index in sorted that caused action
} Animator;

void prepare_sorted(Point *in, int n, Animator *A) {
    Point *pts = malloc(sizeof(Point)*n);
    for (int i=0;i<n;i++) pts[i]=in[i];
    int min=0;
    for (int i=1;i<n;i++) if (pts[i].y < pts[min].y || (pts[i].y==pts[min].y && pts[i].x < pts[min].x)) min=i;
    swapP(&pts[0], &pts[min]);
    p0 = pts[0];
    if (n>1) qsort(&pts[1], n-1, sizeof(Point), compare_angle);
    Point *uniq = malloc(sizeof(Point)*n);
    int m=1;
    for (int i=1;i<n;i++) {
        while (i < n-1 && orientation(p0, pts[i], pts[i+1]) == 0) i++;
        uniq[m++] = pts[i];
    }
    uniq[0] = pts[0];
    A->sorted = malloc(sizeof(Point)*m);
    for (int i=0;i<m;i++) A->sorted[i]=uniq[i];
    A->m = m;
    free(pts); free(uniq);
}

Animator* animator_create(Point *in, int n) {
    Animator *A = calloc(1,sizeof(Animator));
    A->input = in; A->n = n;
    prepare_sorted(in,n,A);
    A->stack = malloc(sizeof(Point)*(A->m+5));
    A->top = 0; A->idx = 0; A->state = STATE_INIT; A->lastAction = 0; A->lastIndex = -1;
    return A;
}
void animator_reset(Animator *A) {
    A->top = 0; A->idx = 0; A->state = STATE_INIT; A->lastAction=0; A->lastIndex=-1;
}
void animator_free(Animator *A){ if(!A) return; free(A->sorted); free(A->stack); free(A); }

int animator_step(Animator *A) {
    if (A->m <= 0) return 0;
    if (A->state == STATE_INIT) {
        if (A->m == 1) { A->stack[A->top++] = A->sorted[0]; A->state = STATE_DONE; return 1; }
        if (A->m == 2) { A->stack[A->top++] = A->sorted[0]; A->stack[A->top++]=A->sorted[1]; A->state=STATE_DONE; return 1; }
        A->stack[A->top++] = A->sorted[0];
        A->stack[A->top++] = A->sorted[1];
        A->stack[A->top++] = A->sorted[2];
        A->idx = 3; A->state = STATE_BUILDING; A->lastAction=2; A->lastIndex=2;
        return 1;
    } else if (A->state == STATE_BUILDING) {
        if (A->idx >= A->m) { A->state = STATE_DONE; return 1; }
        Point cur = A->sorted[A->idx];
        if (A->top > 1 && orientation(A->stack[A->top-2], A->stack[A->top-1], cur) != 1) {
            A->top--; A->lastAction = 1; A->lastIndex = A->idx; return 1; // pop (one step)
        } else {
            A->stack[A->top++] = cur; A->lastAction = 2; A->lastIndex = A->idx; A->idx++; return 1;
        }
    }
    return 0;
}

// ---- text rendering using SDL_ttf if available ----
TTF_Font *gfont = NULL;
int use_ttf = 0;
SDL_Texture* renderText(SDL_Renderer *r, const char *text, SDL_Color color, SDL_Rect *dst) {
    if (!use_ttf) return NULL;
    SDL_Surface *surf = TTF_RenderText_Blended(gfont, text, color);
    if (!surf) return NULL;
    SDL_Texture *tx = SDL_CreateTextureFromSurface(r, surf);
    dst->w = surf->w; dst->h = surf->h;
    SDL_FreeSurface(surf);
    return tx;
}

#undef main
int main(int argc, char **argv) {
    // read points from file
    FILE *fp = fopen("points.txt","r");
    if (!fp) { printf("points.txt not found in current folder.\n"); return 1; }
    int n;
    if (fscanf(fp, "%d", &n) != 1 || n <= 0) { fclose(fp); printf("invalid points.txt\n"); return 1; }
    Point *pts = malloc(sizeof(Point)*n);
    for (int i=0;i<n;i++) fscanf(fp, "%f %f", &pts[i].x, &pts[i].y);
    fclose(fp);

    // prepare animator
    Animator *A = animator_create(pts,n);

    if (SDL_Init(SDL_INIT_VIDEO) != 0) { printf("SDL_Init failed: %s\n", SDL_GetError()); return 1; }
    if (TTF_Init() == 0) {
        // try load a system font (Windows typical path). If not found, TTF will be disabled.
        const char *fontPath = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"; // linux default
        // if running on Windows MSYS2, use system font path
        #ifdef _WIN32
        fontPath = "C:/Windows/Fonts/arial.ttf";
        #endif
        gfont = TTF_OpenFont(fontPath, 14);
        if (gfont) use_ttf = 1;
    }

    SDL_Window *win = SDL_CreateWindow("Security Node Coverage (Convex Hull Animation)",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT, 0);
    SDL_Renderer *rend = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);

    int running = 1;
    SDL_Event ev;
    int autoMode = 0;
    Uint32 lastTick = SDL_GetTicks();

    // do initial step to push first three (if possible)
    animator_step(A);

    while (running) {
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = 0;
            else if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_q) running = 0;
                else if (k == SDLK_SPACE) { animator_step(A); lastTick = SDL_GetTicks(); }
                else if (k == SDLK_a) { autoMode = !autoMode; lastTick = SDL_GetTicks(); }
                else if (k == SDLK_r) { animator_reset(A); animator_step(A); lastTick = SDL_GetTicks(); }
            }
        }

        if (autoMode && A->state != STATE_DONE) {
            Uint32 now = SDL_GetTicks();
            if (now - lastTick >= AUTO_DELAY_MS) { if (!animator_step(A)) autoMode = 0; lastTick = now; }
        }

        // render
        SDL_SetRenderDrawColor(rend, 8,8,8,255);
        SDL_RenderClear(rend);

        // grid
        SDL_SetRenderDrawColor(rend, 40,40,40,255);
        for (int x=0;x<=WIDTH;x+=GRID_SPACING) SDL_RenderDrawLine(rend,x,0,x,HEIGHT);
        for (int y=0;y<=HEIGHT;y+=GRID_SPACING) SDL_RenderDrawLine(rend,0,y,WIDTH,y);

        // show sorted spokes (light)
        if (A->m > 0) {
            SDL_SetRenderDrawColor(rend, 50,50,90,120);
            for (int i=1;i<A->m;i++) SDL_RenderDrawLine(rend, (int)A->sorted[0].x, (int)A->sorted[0].y,
                                                    (int)A->sorted[i].x, (int)A->sorted[i].y);
        }

        // if done -> fill hull with light green; otherwise fill partial stack if >=3
        if (A->top >= 3) {
            SDL_SetRenderDrawBlendMode(rend, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(rend, 0, 220, 60, 90); // lighter green (semi)
            fillPolygon(rend, A->stack, A->top);
            SDL_SetRenderDrawColor(rend, 0, 220, 0, 255);
            // border
            for (int i=0;i<A->top;i++) {
                Point a = A->stack[i];
                Point b = A->stack[(i+1)%A->top];
                SDL_RenderDrawLine(rend, (int)a.x, (int)a.y, (int)b.x, (int)b.y);
            }
        }

        // draw all original points as white filled circles and labels ABOVE node (Option B)
        for (int i=0;i<n;i++) {
            SDL_SetRenderDrawColor(rend, 255,255,255,255);
            drawCircleFilled(rend, (int)pts[i].x, (int)pts[i].y, POINT_RADIUS);
            // label above: P1, P2...
            char buf[16]; snprintf(buf,sizeof(buf),"P%d", i+1);
            if (use_ttf) {
                SDL_Color c = {255,255,255,255};
                SDL_Rect dst = {0,0,0,0};
                SDL_Texture *tx = renderText(rend, buf, c, &dst);
                if (tx) {
                    int lx = (int)pts[i].x - dst.w/2;
                    int ly = (int)pts[i].y - POINT_RADIUS - 6 - dst.h;
                    if (lx < 0) lx = 0;
                    if (ly < 0) ly = 0;
                    dst.x = lx; dst.y = ly;
                    SDL_RenderCopy(rend, tx, NULL, &dst);
                    SDL_DestroyTexture(tx);
                } else {
                    drawLabelFallback(rend, (int)pts[i].x+6, (int)pts[i].y-6, buf);
                }
            } else {
                drawLabelFallback(rend, (int)pts[i].x+6, (int)pts[i].y-6, buf);
            }
        }

        // highlight last action (popped or pushed)
        if (A->lastAction == 1 && A->lastIndex >= 0) {
            Point p = A->sorted[A->lastIndex];
            SDL_SetRenderDrawColor(rend, 255,0,0,200);
            drawCircleFilled(rend, (int)p.x, (int)p.y, POINT_RADIUS+4);
        } else if (A->lastAction == 2 && A->lastIndex >= 0) {
            Point p = A->sorted[A->lastIndex];
            SDL_SetRenderDrawColor(rend, 0,255,255,200);
            drawCircleFilled(rend, (int)p.x, (int)p.y, POINT_RADIUS+4);
        }

        // UI hint using TTF if available, else fallback
        if (use_ttf) {
            SDL_Color c = {200,200,200,255};
            SDL_Rect d={10,8,0,0};
            SDL_Texture *t = renderText(rend, "A:Auto  SPACE:Step  R:Restart  Q:Quit", c, &d);
            if (t) { SDL_RenderCopy(rend, t, NULL, &d); SDL_DestroyTexture(t); }
        } else {
            drawLabelFallback(rend, 120, 12, "A:Auto SPACE:RQ");
        }

        SDL_RenderPresent(rend);
        A->lastAction = 0; // clear highlight (so next step resets)
        SDL_Delay(16);
    }

    // cleanup
    animator_free(A);
    free(pts);
    if (use_ttf && gfont) TTF_CloseFont(gfont);
    if (use_ttf) TTF_Quit();
    SDL_DestroyRenderer(rend);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}

#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define WIDTH 800
#define HEIGHT 600

typedef struct {
    float x, y;
} Point;

Point p0;

void swap(Point *a, Point *b) {
    Point t = *a; *a = *b; *b = t;
}

int orientation(Point a, Point b, Point c) {
    float v = (b.x - a.x)*(c.y - a.y) - (b.y - a.y)*(c.x - a.x);
    if (v == 0) return 0;
    return (v > 0) ? 1 : 2;
}

float distSq(Point a, Point b) {
    return (a.x - b.x)*(a.x - b.x) + (a.y - b.y)*(a.y - b.y);
}

int compare(const void *a, const void *b) {
    Point *p1 = (Point*)a;
    Point *p2 = (Point*)b;

    int o = orientation(p0, *p1, *p2);
    if (o == 0)
        return distSq(p0, *p1) < distSq(p0, *p2) ? -1 : 1;
    return (o == 1) ? -1 : 1;
}

// Graham Scan: return hull size
int convexHull(Point *p, int n, Point *hull) {
    int ymin = p[0].y, min = 0;
    for (int i = 1; i < n; i++)
        if (p[i].y < ymin || (p[i].y == ymin && p[i].x < p[min].x))
            ymin = p[i].y, min = i;

    swap(&p[0], &p[min]);
    p0 = p[0];

    qsort(&p[1], n-1, sizeof(Point), compare);

    int m = 1;
    for (int i = 1; i < n; i++) {
        while (i < n-1 && orientation(p0, p[i], p[i+1]) == 0)
            i++;
        p[m] = p[i];
        m++;
    }

    if (m < 3) return m;

    int top = 2;
    hull[0] = p[0];
    hull[1] = p[1];
    hull[2] = p[2];

    for (int i = 3; i < m; i++) {
        while (orientation(hull[top-1], hull[top], p[i]) != 1)
            top--;
        hull[++top] = p[i];
    }

    return top + 1;
}

// Simple polygon fill using scanlines
void fillPolygon(SDL_Renderer* renderer, Point *pts, int n) {
    for (int y = 0; y < HEIGHT; y++) {
        int interCount = 0;
        float interX[100];

        for (int i = 0; i < n; i++) {
            Point p1 = pts[i];
            Point p2 = pts[(i+1) % n];

            if ((y > p1.y && y <= p2.y) || (y > p2.y && y <= p1.y)) {
                float x = p1.x + (float)(y - p1.y) * (p2.x - p1.x) /
                                        (p2.y - p1.y);
                interX[interCount++] = x;
            }
        }

        for (int i = 0; i < interCount - 1; i++)
            for (int j = i + 1; j < interCount; j++)
                if (interX[i] > interX[j]) {
                    float tmp = interX[i];
                    interX[i] = interX[j];
                    interX[j] = tmp;
                }

        for (int i = 0; i < interCount; i += 2)
            SDL_RenderDrawLine(renderer, interX[i], y, interX[i+1], y);
    }
}

void drawPoint(SDL_Renderer *r, int x, int y) {
    SDL_Rect rect = {x-3, y-3, 6, 6};
    SDL_RenderFillRect(r, &rect);
}

#undef main
int main() {
    int n;
    printf("Enter number of points: ");
    scanf("%d", &n);

    Point points[n], hull[n];

    printf("Enter coordinates (0–800 for x, 0–600 for y):\n");
    for (int i = 0; i < n; i++)
        scanf("%f %f", &points[i].x, &points[i].y);

    int h = convexHull(points, n, hull);

    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window *win = SDL_CreateWindow("Convex Hull Visualization",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT, 0);
    SDL_Renderer *r = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);

    int running = 1; SDL_Event e;

    while (running) {
        while (SDL_PollEvent(&e))
            if (e.type == SDL_QUIT) running = 0;

        SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
        SDL_RenderClear(r);

        SDL_SetRenderDrawColor(r, 0, 255, 0, 80);
        fillPolygon(r, hull, h);

        SDL_SetRenderDrawColor(r, 0, 255, 0, 255);
        for (int i = 0; i < h; i++)
            SDL_RenderDrawLine(r, hull[i].x, hull[i].y,
                                    hull[(i+1) % h].x, hull[(i+1) % h].y);

        SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
        for (int i = 0; i < n; i++)
            drawPoint(r, points[i].x, points[i].y);

        SDL_RenderPresent(r);
    }

    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}

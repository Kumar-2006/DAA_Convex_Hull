#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int x, y;
} Point;

Point p0;

// Utility to swap points
void swap(Point *a, Point *b) {
    Point temp = *a;
    *a = *b;
    *b = temp;
}

// Find orientation of (p, q, r)
int orientation(Point p, Point q, Point r) {
    int val = (q.x - p.x) * (r.y - p.y) -
              (q.y - p.y) * (r.x - p.x);

    if (val == 0) return 0;      // collinear
    return (val > 0) ? 1 : 2;    // 1 = CCW, 2 = CW
}

// Distance squared
int distSq(Point p1, Point p2) {
    return (p1.x - p2.x)*(p1.x - p2.x) +
           (p1.y - p2.y)*(p1.y - p2.y);
}

// For sorting by polar angle
int compare(const void *vp1, const void *vp2) {
    Point *a = (Point*)vp1;
    Point *b = (Point*)vp2;

    int o = orientation(p0, *a, *b);

    if (o == 0)
        return (distSq(p0, *a) <= distSq(p0, *b)) ? -1 : 1;

    return (o == 1) ? -1 : 1; // CCW first
}

// Next-to-top element of stack
Point nextToTop(Point *stack, int top) {
    return stack[top - 2];
}

// Graham Scan Convex Hull
int convexHull(Point *points, int n, Point *hull) {
    int ymin = points[0].y, min = 0;

    // Find lowest y-coordinate
    for (int i = 1; i < n; i++) {
        if ((points[i].y < ymin) ||
           (points[i].y == ymin && points[i].x < points[min].x)) {
            ymin = points[i].y;
            min = i;
        }
    }

    // Move pivot to first position
    swap(&points[0], &points[min]);
    p0 = points[0];

    // Sort remaining points by polar angle
    qsort(&points[1], n - 1, sizeof(Point), compare);

    // Build hull
    int top = 0;
    hull[top++] = points[0];
    hull[top++] = points[1];
    hull[top++] = points[2];

    for (int i = 3; i < n; i++) {
        while (top > 1 &&
               orientation(nextToTop(hull, top), hull[top - 1], points[i]) != 1)
            top--;
        hull[top++] = points[i];
    }

    return top; // number of hull points
}

int main() {
    int n;
    printf("Enter number of secure nodes: ");
    scanf("%d", &n);

    Point points[n], hull[n];

    printf("Enter coordinates (x y):\n");
    for (int i = 0; i < n; i++)
        scanf("%d %d", &points[i].x, &points[i].y);

    int hullSize = convexHull(points, n, hull);

    printf("\nConvex Hull (Secure Coverage Region):\n");
    for (int i = 0; i < hullSize; i++)
        printf("(%d, %d)\n", hull[i].x, hull[i].y);

    return 0;
}

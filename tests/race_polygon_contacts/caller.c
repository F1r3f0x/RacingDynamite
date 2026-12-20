#include <stdint.h>

typedef struct Point { float x; float z; } Point;
extern int Race_FindPolygonEdgeContacts(const volatile Point *a, int countA, const volatile Point *b, int countB);
extern volatile float g_raceCollisionCenterX;
extern volatile float g_raceCollisionCenterZ;

int main(void)
{
    Point a[4] = {{0.0f, 0.0f}, {4.0f, 0.0f}, {4.0f, 4.0f}, {0.0f, 4.0f}};
    Point b[4] = {{2.0f, 2.0f}, {6.0f, 2.0f}, {6.0f, 6.0f}, {2.0f, 6.0f}};
    int rc = Race_FindPolygonEdgeContacts(a, 4, b, 4);
    if (rc != 1 || g_raceCollisionCenterX < 2.9f || g_raceCollisionCenterX > 3.1f ||
        g_raceCollisionCenterZ < 2.9f || g_raceCollisionCenterZ > 3.1f) {
        return 86;
    }
    return 0;
}

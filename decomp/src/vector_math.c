/*
 * vector_math.c - Recovered double-vector operations
 * Target: IGN_WIN.EXE (Windows standard release, 1997)
 */

#include "math3d.h"
#include <math.h>

/*
 * @original Vec3d_NormalizedDiffDot (IGN_WIN.EXE @ 0x00465910, math3d.c)
 * @fidelity EXACT
 */
double Vec3d_NormalizedDiffDot(const Vec3d *target, const Vec3d *a, const Vec3d *b) {
    Vec3d tmp;

    tmp = *a;
    Vec3d_Subtract(&tmp, b);
    Vec3d_Normalize(&tmp);
    return Vec3d_DotProduct(&tmp, target);
}



/*
 * @original Vec3d_ComputeNormal (IGN_WIN.EXE @ 0x00465980, math3d.c)
 * @fidelity EXACT
 */
void Vec3d_ComputeNormal(const Vec3d *a, const Vec3d *b, const Vec3d *c, Vec3d *out) {
    Vec3d v1;
    Vec3d v2;

    v1 = *a;
    Vec3d_Subtract(&v1, b);
    v2 = *c;
    Vec3d_Subtract(&v2, b);
    Vec3d_Normalize(&v1);
    Vec3d_Normalize(&v2);
    Vec3d_CrossProduct(&v1, &v2, out);
}

/*
 * @original Vec3d_CrossProduct (IGN_WIN.EXE @ 0x00465A00, math3d.c)
 * @fidelity EXACT
 */
void Vec3d_CrossProduct(const Vec3d *a, const Vec3d *b, Vec3d *out) {
    out->x = a->y * b->z - b->y * a->z;
    out->y = b->x * a->z - a->x * b->z;
    out->z = a->x * b->y - b->x * a->y;
}

/*
 * @original Vec3d_Distance (IGN_WIN.EXE @ 0x00465A40, math3d.c)
 * @fidelity EXACT
 */
double Vec3d_Distance(const Vec3d *a, const Vec3d *b) {
    double dy;
    double dz;
    double dx;

    dy = a->y - b->y;
    dz = a->z - b->z;
    dx = a->x - b->x;
    dy = dy * dy;
    dy += dz * dz;
    dy += dx * dx;
    return sqrt(dy);
}

/*
 * @original Vec3d_DistanceSquared (IGN_WIN.EXE @ 0x00465A70, math3d.c)
 * @fidelity EXACT
 */
double Vec3d_DistanceSquared(const Vec3d *a, const Vec3d *b) {
    double dy;
    double dz;
    double dx;

    dy = a->y - b->y;
    dz = a->z - b->z;
    dx = a->x - b->x;
    dy = dy * dy;
    dy += dz * dz;
    dy += dx * dx;
    return dy;
}

/*
 * @original Vec3d_Length (IGN_WIN.EXE @ 0x00465AA0, math3d.c)
 * @fidelity EXACT
 */
double Vec3d_Length(const Vec3d *v) {
    double squared = v->x * v->x;
    squared += v->y * v->y;
    squared += v->z * v->z;
    return sqrt(squared);
}

/* Original FCOM uses binary32 positive zero at VA0047AF14. */
/* VA 0x47af10: binary32 unit and zero, shared with the binary mesh importer. */
extern const volatile float g_math3dUnitAndZero[2];

/*
 * @original Vec3d_Normalize (IGN_WIN.EXE @ 0x00465AC0, math3d.c)
 * @fidelity EXACT
 */
void Vec3d_Normalize(Vec3d *v) {
    float len;

    len = (float)Vec3d_Length(v);
    if (len != g_math3dUnitAndZero[1]) {
        Vec3d_ScaleDiv(v, len);
    }
}

/*
 * @original Vec3d_ScaleDiv (IGN_WIN.EXE @ 0x00465B00, math3d.c)
 * @fidelity EXACT
 */
void Vec3d_ScaleDiv(Vec3d *v, float scale) {
    v->x /= (double)scale;
    v->y /= (double)scale;
    v->z /= (double)scale;
}

/*
 * @original Vec3d_ScaleMul (IGN_WIN.EXE @ 0x00465B20, math3d.c)
 * @fidelity EXACT
 */
void Vec3d_ScaleMul(Vec3d *v, float scale) {
    v->x *= (double)scale;
    v->y *= (double)scale;
    v->z *= (double)scale;
}

/*
 * @original Vec3d_Subtract (IGN_WIN.EXE @ 0x00465B40, math3d.c)
 * @fidelity EXACT
 */
void Vec3d_Subtract(Vec3d *a, const Vec3d *b) {
    a->x -= b->x;
    a->y -= b->y;
    a->z -= b->z;
}

/*
 * @original Vec3d_Add (IGN_WIN.EXE @ 0x00465B70, math3d.c)
 * @fidelity EXACT
 */
const Vec3d *Vec3d_Add(Vec3d *a, const Vec3d *b) {
    a->x = b->x + a->x;
    a->y = b->y + a->y;
    a->z = b->z + a->z;
    return b;
}
/* Keep the component products in x87 precision; this helper is actually inlined. */
static __inline double Vec3d_ComponentProduct(double left, double right)
{
    return left * right;
}

/*
 * @original Vec3d_DotProduct (IGN_WIN.EXE @ 0x00465960, original Windows source unknown)
 * @fidelity EXACT
 */
double Vec3d_DotProduct(const Vec3d *a, const Vec3d *b) {
    typedef char DotVector24[(sizeof(Vec3d) == 24) ? 1 : -1];
    typedef char DotX0[(offsetof(Vec3d, x) == 0) ? 1 : -1];
    typedef char DotY8[(offsetof(Vec3d, y) == 8) ? 1 : -1];
    typedef char DotZ16[(offsetof(Vec3d, z) == 16) ? 1 : -1];
    return (Vec3d_ComponentProduct(a->y, b->y)
          + Vec3d_ComponentProduct(a->z, b->z))
          + Vec3d_ComponentProduct(a->x, b->x);
}

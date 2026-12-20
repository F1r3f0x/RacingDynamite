#include "race_collision_math.h"
#include <string.h>

static int fail(int code) { (void)code; return 86; }

static void init_car(RaceCollisionMathState *c, double x, double z, double vx, double vz,
                     double r, double half_x, double half_z)
{
    memset(c, 0, sizeof(*c));
    c->mass = 100.0;
    c->inertia = 50.0;
    c->restitution = 0.5;
    c->x = x;
    c->z = z;
    c->vx = vx;
    c->vz = vz;
    c->radius = r;
    c->unscaled[0].x = x - half_x; c->unscaled[0].z = z - half_z;
    c->unscaled[1].x = x + half_x; c->unscaled[1].z = z - half_z;
    c->unscaled[2].x = x + half_x; c->unscaled[2].z = z + half_z;
    c->unscaled[3].x = x - half_x; c->unscaled[3].z = z + half_z;
}

int main(void)
{
    RaceCollisionMathState a, b;

    /* Too far apart: returns 0 */
    init_car(&a, 0.0, 0.0, 5.0, 0.0, 2.0, 1.0, 1.0);
    init_car(&b, 10.0, 0.0, -5.0, 0.0, 2.0, 1.0, 1.0);
    if (Race_FindVehiclePairContacts(&a, &b) != 0) return fail(1);

    /* Overlapping quads: returns 1 and writes contact point */
    init_car(&a, 0.0, 0.0, 10.0, 0.0, 5.0, 2.0, 1.5);
    init_car(&b, 3.0, 0.5, -10.0, 0.0, 5.0, 2.0, 1.5);
    if (Race_FindVehiclePairContacts(&a, &b) != 1) return fail(2);
    if (a.contact_x == 0.0 && a.contact_z == 0.0) return fail(3);
    if (a.contact_x != b.contact_x || a.contact_z != b.contact_z) return fail(4);

    return 0;
}

// Inspect the private thread-local contact scratch without exporting it to the engine.
#include "math3d.h"
#include <stdio.h>
#include "obstacle_math.c"

int main(void) {
    int op;
    while ((op = getchar()) != EOF) {
        if (op == 'p') {
            RaceCollisionPoint a[16], b[16];
            int n = getchar(), m = getchar();
            if ((unsigned)n > 16 || (unsigned)m > 16 ||
                fread(a, sizeof(*a), n, stdin) != (size_t)n ||
                fread(b, sizeof(*b), m, stdin) != (size_t)m) return 1;
            g_raceCollisionCenterX = g_raceCollisionCenterZ = g_raceCollisionAngle = 0;
            for (int j = 0; j < 8; ++j)
                g_raceCollisionContactX[j] = g_raceCollisionContactZ[j] = 0;
            int32_t rc = Race_FindPolygonEdgeContacts(a, n, b, m);
            float result[19] = {g_raceCollisionCenterX, g_raceCollisionCenterZ, g_raceCollisionAngle};
            for (int j = 0; j < 8; ++j) {
                result[j+3] = g_raceCollisionContactX[j];
                result[j+11] = g_raceCollisionContactZ[j];
            }
            fwrite(&rc, sizeof(rc), 1, stdout);
            fwrite(result, sizeof(result), 1, stdout);
        } else if (op == 's') {
            double d;
            float f;
            int32_t i;
            if (!fread(&d, sizeof(d), 1, stdin) || !fread(&f, sizeof(f), 1, stdin) ||
                !fread(&i, sizeof(i), 1, stdin)) return 1;
            int32_t result[] = {Menu_SignDouble(d), Race_CollisionFloatSignBits(f),
                                Math_SignInt(i), (int32_t)Math_SignDouble(d)};
            fwrite(result, sizeof(result), 1, stdout);
        } else if (op == 'i') {
            float contact[3];
            RaceCollisionImpulseBody bodies[2];
            if (!fread(contact, sizeof(contact), 1, stdin) ||
                !fread(bodies, sizeof(bodies), 1, stdin)) return 1;
            g_raceCollisionCenterX = contact[0];
            g_raceCollisionCenterZ = contact[1];
            g_raceCollisionAngle = contact[2];
            int32_t rc = Race_SolveCollisionImpulse(bodies, bodies + 1);
            fwrite(&rc, sizeof(rc), 1, stdout);
            fwrite(bodies, sizeof(bodies), 1, stdout);
        } else if (op == 'r') {
            RaceCollisionReflection packet;
            if (!fread(&packet, sizeof(packet), 1, stdin)) return 1;
            Race_ReflectVelocityOnNormal(&packet);
            fwrite(&packet, sizeof(packet), 1, stdout);
        } else if (op == 'v') {
            RaceCollisionMathState a, b;
            if (!fread(&a, 0x1d0, 1, stdin) || !fread(&b, 0x1d0, 1, stdin)) return 1;
            int32_t rc = Race_FindVehiclePairContacts(&a, &b);
            fwrite(&rc, sizeof(rc), 1, stdout);
            fwrite(&a, 0x1d0, 1, stdout);
            fwrite(&b, 0x1d0, 1, stdout);
        } else return 1;
    }
    return ferror(stdin) || ferror(stdout);
}

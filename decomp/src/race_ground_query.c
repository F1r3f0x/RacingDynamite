/* Complete native track-triangle query; original source/TU name unknown. */
#include "race_ground_query.h"
#include "log.h"

const char g_raceGroundQueryOverflowMessage[25] = "N\344, nu g\345r det f\366rl\345ngt\n";

/* The native integer lanes wrap before signed interpretation/division. */
#define RG_ADD(a, b) ((int32_t)((uint32_t)(a) + (uint32_t)(b)))
#define RG_SUB(a, b) ((int32_t)((uint32_t)(a) - (uint32_t)(b)))
#define RG_MUL(a, b) ((int32_t)((uint32_t)(a) * (uint32_t)(b)))
#define RG_ABS(a)                                                                                       \
    ((int32_t)(((uint32_t)(a) ^ (uint32_t)((int32_t)(a) >> 31)) - (uint32_t)((int32_t)(a) >> 31)))
#define RG_STATE g_raceGroundQueryState
#define RG_RECORD(n)                                                                                    \
    ((volatile RaceGroundCandidate *)(uintptr_t)((uint32_t)(uintptr_t)&RG_STATE                         \
                                                     .candidate_address_window[0] +                     \
                                                 ((uint32_t)(n) << 6)))
#define RG_CONTACT(home, n, wheel)                                                                      \
    (*(uint32_t volatile *)(uintptr_t)((uint32_t)(uintptr_t)g_pGameRacerStates +                        \
                                       (uint32_t)RG_MUL(g_ActiveVehicleIndex, 0x484c) + (home) +        \
                                       ((uint32_t)RG_ADD((n), RG_MUL((wheel), 10)) << 2)))
#define RG_VERTEX(mesh, index)                                                                          \
    ((const volatile LisaObjectVertex *)(uintptr_t)((uint32_t)(uintptr_t)(mesh) + 8u +                  \
                                                    (uint32_t)RG_MUL((index), 12)))

/* @original Race_QueryGroundSurface (IGN_WIN.EXE @ 0x00427DC0, original source unknown)
 * @fidelity EXACT
 */
const volatile RaceRoadResetGroundView *__cdecl Race_QueryGroundSurface(int32_t x, int32_t y, int32_t z,
                                                             int32_t mask, int32_t margin)
{
    int32_t object_index = 0, triangle_index, count = 0, special_hit = 0;
    int32_t radius, tx, ty, tz, kind, edge, previous, inside;
    int32_t edge_z, dx, dz, crossing, numerator, denominator;
    int32_t average, distance, nearest_distance, nearest_index;
    int32_t ax, ay, az, bx, by, bz, cx, cy, cz, left, right;
    uint32_t i0, i1, i2, triangle_address;
    const volatile LisaSpatialObject *object;
    const volatile LisaObjectMesh *mesh;
    const volatile RaceGroundTriangleView *triangle;
    volatile RaceGroundCandidate *out, *chosen;

    radius =
        *(int32_t volatile *)(uintptr_t)((uint32_t)(uintptr_t)g_pGameRacerStates +
                                         (uint32_t)RG_MUL(g_ActiveVehicleIndex, 0x484c) + 0x274u) == 0
            ? 600
            : 900;
    /* Normal surfaces collect candidates. Special objects publish directly
     * and gate on the previous result, even across separate queries. */
    while (object_index < ((volatile LisaCamera *)g_lisaCamera)->visible_object_count) {
        object = (const volatile LisaSpatialObject *)g_lisaVisibleObjects[object_index];
        ty = object->position_y;
        tx = object->position_x;
        tz = object->position_z;
        mesh = object->mesh;
        kind = (int16_t)object->option_a;
        if (kind < 100) {
            x = RG_SUB(x, tx);
            triangle_address = (uint32_t)(uintptr_t)mesh + 8u + (uint32_t)RG_MUL(mesh->vertex_count, 12);
            z = RG_SUB(z, tz);
            y = RG_SUB(y, ty);
            if (RG_ABS(x) < radius && RG_ABS(z) < radius) {

                triangle_index = 0;
                triangle = (const volatile RaceGroundTriangleView *)(uintptr_t)triangle_address;
                out = RG_RECORD(count);
                while (triangle_index < mesh->polygon_count) {

                    i0 = triangle->indices[0];
                    i1 = triangle->indices[1];
                    i2 = triangle->indices[2];
                    RG_STATE.x[0] = RG_VERTEX(mesh, i0)->x;
                    RG_STATE.x[1] = RG_VERTEX(mesh, i1)->x;
                    RG_STATE.x[2] = RG_VERTEX(mesh, i2)->x;
                    RG_STATE.z[0] = RG_VERTEX(mesh, i0)->z;
                    RG_STATE.z[1] = RG_VERTEX(mesh, i1)->z;
                    RG_STATE.z[2] = RG_VERTEX(mesh, i2)->z;

                    average = RG_ADD(RG_ADD(RG_STATE.x[1], RG_STATE.x[2]), RG_STATE.x[0]) / 3;
                    dx = RG_SUB(average, x);
                    if (RG_ABS(dx) >= 200)
                        goto normal_triangle_next;
                    average = RG_ADD(RG_ADD(RG_STATE.z[1], RG_STATE.z[2]), RG_STATE.z[0]) / 3;
                    dz = RG_SUB(average, z);
                    if (RG_ABS(dz) >= 200)
                        goto normal_triangle_next;

                    RG_STATE.y[0] = RG_VERTEX(mesh, i0)->y;
                    RG_STATE.y[1] = RG_VERTEX(mesh, i1)->y;
                    RG_STATE.y[2] = RG_VERTEX(mesh, i2)->y;
                    edge = 0;
                    previous = 2;
                    inside = 0;
                    do {
                        edge_z = RG_STATE.z[edge];
                        if ((edge_z <= z && z < RG_STATE.z[previous]) ||
                            (RG_STATE.z[previous] <= z && z < edge_z)) {
                            numerator = RG_MUL(RG_SUB(RG_STATE.x[previous], RG_STATE.x[edge]),
                                               RG_SUB(z, edge_z));
                            denominator = RG_SUB(RG_STATE.z[previous], edge_z);
                            crossing = RG_ADD(RG_STATE.x[edge], numerator / denominator);
                            if (x < crossing)
                                inside = !inside;
                        }
                        previous = edge;
                        ++edge;
                    } while (edge < 3);
                    if (inside) {

                        if ((triangle->material & 0xffff0000u) < 0x280000u ||
                            (triangle->material & 0xffff0000u) > 0x4f0000u) {
                            if (mask > 0) {
                                RG_CONTACT(0x3dcu, count, mask) = (uint32_t)(uintptr_t)object;
                                RG_CONTACT(0x47cu, count, mask) = (uint32_t)(uintptr_t)triangle;
                            }
                            out->material = triangle->material >> 16;
                            out->offset_x = tx;
                            out->offset_y = ty;
                            out->offset_z = tz;
                            out->vertices[0].x = RG_STATE.x[0];
                            out->vertices[0].y = RG_STATE.y[0];
                            out->vertices[0].z = RG_STATE.z[0];
                            out->vertices[1].x = RG_STATE.x[1];
                            out->vertices[1].y = RG_STATE.y[1];
                            out->vertices[1].z = RG_STATE.z[1];
                            out->vertices[2].x = RG_STATE.x[2];
                            out->vertices[2].y = RG_STATE.y[2];
                            out->vertices[2].z = RG_STATE.z[2];
                            out->object_self = (uint32_t)(uintptr_t)object->self;
                            count = RG_ADD(count, 1);
                            out->option_b = (int16_t)object->option_b;
                            out->kind = (int16_t)object->option_a;
                            out = (volatile RaceGroundCandidate *)(uintptr_t)((uint32_t)(uintptr_t)out +
                                                                              64u);
                            /* Warn after the ninth write. Do not clamp the cursor. */
                            if ((uint32_t)(uintptr_t)out >
                                (uint32_t)(uintptr_t)&RG_STATE.candidate_address_window[512])
                                Log_Printf(g_raceGroundQueryOverflowMessage);
                        }
                    }

                normal_triangle_next:
                    triangle = (const volatile RaceGroundTriangleView *)(uintptr_t)((uint32_t)(uintptr_t)
                                                                                        triangle +
                                                                                    44u);
                    triangle_index = RG_ADD(triangle_index, 1);
                }
            }
            x = RG_ADD(x, tx);
            y = RG_ADD(y, ty);
            z = RG_ADD(z, tz);
        } else if (kind >= 300 && kind < 350 && RG_STATE.result.words[0] < 350 &&
                   RG_STATE.result.words[0] >= 0) {
            x = RG_SUB(x, tx);
            triangle_address = (uint32_t)(uintptr_t)mesh + 8u + (uint32_t)RG_MUL(mesh->vertex_count, 12);
            z = RG_SUB(z, tz);
            y = RG_SUB(y, ty);
            if (RG_ABS(x) < radius && RG_ABS(z) < radius && RG_ABS(y) < 190) {

                triangle_index = 0;
                triangle = (const volatile RaceGroundTriangleView *)(uintptr_t)triangle_address;
                while (triangle_index < mesh->polygon_count) {

                    i0 = triangle->indices[0];
                    i1 = triangle->indices[1];
                    i2 = triangle->indices[2];
                    RG_STATE.x[0] = RG_VERTEX(mesh, i0)->x;
                    RG_STATE.x[1] = RG_VERTEX(mesh, i1)->x;
                    RG_STATE.x[2] = RG_VERTEX(mesh, i2)->x;
                    RG_STATE.z[0] = RG_VERTEX(mesh, i0)->z;
                    RG_STATE.z[1] = RG_VERTEX(mesh, i1)->z;
                    RG_STATE.z[2] = RG_VERTEX(mesh, i2)->z;

                    RG_STATE.y[0] = RG_VERTEX(mesh, i0)->y;
                    RG_STATE.y[1] = RG_VERTEX(mesh, i1)->y;
                    RG_STATE.y[2] = RG_VERTEX(mesh, i2)->y;
                    edge = 0;
                    previous = 2;
                    inside = 0;
                    do {
                        edge_z = RG_STATE.z[edge];
                        if ((edge_z <= z && z < RG_STATE.z[previous]) ||
                            (RG_STATE.z[previous] <= z && z < edge_z)) {
                            numerator = RG_MUL(RG_SUB(RG_STATE.x[previous], RG_STATE.x[edge]),
                                               RG_SUB(z, edge_z));
                            denominator = RG_SUB(RG_STATE.z[previous], edge_z);
                            crossing = RG_ADD(RG_STATE.x[edge], numerator / denominator);
                            if (x < crossing)
                                inside = !inside;
                        }
                        previous = edge;
                        ++edge;
                    } while (edge < 3);
                    if (inside) {

                        special_hit = 1;
                        RG_STATE.result.words[0] = (int16_t)object->option_a;
                        RG_STATE.result.words[1] = tx;
                        RG_STATE.result.words[2] = ty;
                        RG_STATE.result.words[3] = tz;
                        RG_STATE.result.words[4] = RG_STATE.x[0];
                        RG_STATE.result.words[5] = RG_STATE.y[0];
                        RG_STATE.result.words[6] = RG_STATE.z[0];
                        RG_STATE.result.words[7] = RG_STATE.x[1];
                        RG_STATE.result.words[8] = RG_STATE.y[1];
                        RG_STATE.result.words[9] = RG_STATE.z[1];
                        RG_STATE.result.words[10] = RG_STATE.x[2];
                        RG_STATE.result.words[11] = RG_STATE.y[2];
                        RG_STATE.result.words[12] = RG_STATE.z[2];
                        RG_STATE.result.words[13] = (int32_t)(uintptr_t)object->self;
                        RG_STATE.result.words[14] = (int16_t)object->option_b;
                        RG_STATE.result.words[15] = (int16_t)object->option_a;
                        break;
                    }

                    triangle = (const volatile RaceGroundTriangleView *)(uintptr_t)((uint32_t)(uintptr_t)
                                                                                        triangle +
                                                                                    44u);
                    triangle_index = RG_ADD(triangle_index, 1);
                }
            }
            x = RG_ADD(x, tx);
            y = RG_ADD(y, ty);
            z = RG_ADD(z, tz);
        }
        object_index = RG_ADD(object_index, 1);
    }
    if (mask > 0) {
        RG_CONTACT(0x3dcu, count, mask) = 0;
        RG_CONTACT(0x47cu, count, mask) = 0;
    }
    /* Contacts still terminate when a special object overrides the plane. */
    if (special_hit)
        return &RG_STATE.result;
    if (count > 0) {
        nearest_index = 0;
        nearest_distance = 1000000;
        triangle_index = 0;
        while (triangle_index < count) {
            chosen = RG_RECORD(triangle_index);
            average = RG_ADD(RG_ADD(RG_ADD(chosen->vertices[1].y, RG_MUL(chosen->offset_y, -3)),
                                    chosen->vertices[0].y),
                             chosen->vertices[2].y) /
                      3;
            distance = RG_ADD(RG_ADD(y, margin), average);
            if (distance < nearest_distance && distance >= 0 &&
                RG_MUL(RG_SUB(chosen->vertices[2].z, chosen->vertices[1].z),
                       RG_SUB(chosen->vertices[0].x, chosen->vertices[1].x)) !=
                    RG_MUL(RG_SUB(chosen->vertices[0].z, chosen->vertices[1].z),
                           RG_SUB(chosen->vertices[2].x, chosen->vertices[1].x))) {
                nearest_index = triangle_index;
                nearest_distance = distance;
            }
            triangle_index = RG_ADD(triangle_index, 1);
        }
        chosen = RG_RECORD(nearest_index);
        bx = chosen->vertices[1].x;
        by = chosen->vertices[1].y;
        bz = chosen->vertices[1].z;
        ax = RG_SUB(chosen->vertices[0].x, bx);
        ay = RG_SUB(chosen->vertices[0].y, by);
        az = RG_SUB(chosen->vertices[0].z, bz);
        cx = RG_SUB(chosen->vertices[2].x, bx);
        cy = RG_SUB(chosen->vertices[2].y, by);
        cz = RG_SUB(chosen->vertices[2].z, bz);
        left = RG_MUL(az, cx);
        right = RG_MUL(cz, ax);
        if (left != right && nearest_distance < 1000000) {
            RG_STATE.result.words[2] = RG_SUB(left, right);
            RG_STATE.result.words[0] = (int32_t)chosen->material;
            RG_STATE.result.words[1] = RG_SUB(RG_MUL(cz, ay), RG_MUL(cy, az));
            RG_STATE.result.words[3] = RG_SUB(RG_MUL(cy, ax), RG_MUL(ay, cx));
            tx = chosen->offset_x;
            ty = chosen->offset_y;
            tz = chosen->offset_z;
            RG_STATE.result.words[4] = RG_ADD(chosen->vertices[0].x, tx);
            RG_STATE.result.words[5] = RG_SUB(chosen->vertices[0].y, ty);
            RG_STATE.result.words[6] = RG_ADD(chosen->vertices[0].z, tz);
            RG_STATE.result.words[7] = RG_ADD(bx, tx);
            RG_STATE.result.words[8] = RG_SUB(by, ty);
            RG_STATE.result.words[9] = RG_ADD(bz, tz);
            RG_STATE.result.words[10] = RG_ADD(chosen->vertices[2].x, tx);
            RG_STATE.result.words[11] = RG_SUB(chosen->vertices[2].y, ty);
            RG_STATE.result.words[12] = RG_ADD(chosen->vertices[2].z, tz);
            RG_STATE.result.words[13] = (int32_t)chosen->object_self;
            RG_STATE.result.words[14] = chosen->option_b;
            RG_STATE.result.words[15] = chosen->kind;
            return &RG_STATE.result;
        }
    }
    /* A miss invalidates only the tag. */
    RG_STATE.result.words[0] = -1;
    return &RG_STATE.result;
}

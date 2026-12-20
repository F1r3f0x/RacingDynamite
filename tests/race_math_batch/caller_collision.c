/* Native caller for Race_ApplySceneCollisionResponse (collision scene response math). */
#include <stdint.h>
#include <string.h>

typedef struct RaceCollisionMathState RaceCollisionMathState;
extern int32_t Race_ApplySceneCollisionResponse(RaceCollisionMathState *state, double x, double z, double angle);

int main(void)
{
    uint8_t state[0x200];
    int32_t hit;

    memset(state, 0, sizeof(state));
    *(double *)(state + 0x00) = 1.0;   /* mass */
    *(double *)(state + 0x08) = 2.0;   /* inertia */
    *(double *)(state + 0x10) = 0.5;   /* restitution */
    *(double *)(state + 0x30) = 0.0;   /* angular vel */
    *(double *)(state + 0x68) = 0.0;   /* center x */
    *(double *)(state + 0x70) = 0.0;   /* center z */
    *(double *)(state + 0x78) = 0.0;   /* vx */
    *(double *)(state + 0x80) = 10.0;  /* vz */

    /* Separating contact (angle = 0, x=1, z=0, vx=0, vz=10 -> s1=-1, s2=1? Check!) */
    /* Wait: dx=1, dz=0, ca=0, sa=1 -> s1=sign(-1)=-1; p1=0, p2=10 -> v_n=0, v_t=0 -> use x=1, z=1, angle=0 -> s1=1, v_n=10, v_t=0 -> s2=1 */
    hit = Race_ApplySceneCollisionResponse((RaceCollisionMathState *)state, 1.0, 1.0, 0.0);
    if (hit != 1)
        return 86;
    if (*(double *)(state + 0x1b8) <= 0.0)
        return 87;

    /* Zero velocity mismatch -> early return 0 */
    memset(state, 0, sizeof(state));
    *(double *)(state + 0x00) = 1.0;
    *(double *)(state + 0x08) = 2.0;
    *(double *)(state + 0x78) = 10.0;
    *(double *)(state + 0x80) = 0.0;
    hit = Race_ApplySceneCollisionResponse((RaceCollisionMathState *)state, 0.0, 1.0, 0.5);
    if (hit != 0)
        return 87;

    return 0;
}

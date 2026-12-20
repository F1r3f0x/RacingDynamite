/* Native caller for Race_ReflectVelocityOnNormal (yaw/pitch velocity reflection). */
#include <stdint.h>
#include <string.h>

typedef struct {
    double normal[3];
    double velocity[3];
} LocalReflection;

extern void __cdecl Race_ReflectVelocityOnNormal(LocalReflection *packet);

int main(void)
{
    LocalReflection pkt;
    memset(&pkt, 0, sizeof(pkt));
    pkt.normal[0] = 1.0;
    pkt.normal[1] = 0.0;
    pkt.normal[2] = 0.0;
    pkt.velocity[0] = -3.0;
    pkt.velocity[1] = 1.0;
    pkt.velocity[2] = 2.0;

    Race_ReflectVelocityOnNormal(&pkt);
    /* Reflection across +X flips vx from -3 to +3 */
    if (pkt.velocity[0] < 2.999999 || pkt.velocity[0] > 3.000001) {
        return 86;
    }
    if (pkt.velocity[1] < 0.999999 || pkt.velocity[1] > 1.000001) {
        return 87;
    }
    if (pkt.velocity[2] < 1.999999 || pkt.velocity[2] > 2.000001) {
        return 88;
    }
    return 0;
}

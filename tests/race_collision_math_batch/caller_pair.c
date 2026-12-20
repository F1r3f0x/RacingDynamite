/* Native caller for Race_ResolveVehiclePairResponse (collision pair response). */
#include <stdint.h>
#include <string.h>

extern int32_t Race_ResolveVehiclePairResponse(void *a, void *b, double x, double z, double angle);

static uint8_t s_a[512];
static uint8_t s_b[512];

int main(void)
{
    int32_t rc;
    memset(s_a, 0, sizeof(s_a));
    memset(s_b, 0, sizeof(s_b));

    *(double *)(s_a + 0x00) = 2.0;  /* mass */
    *(double *)(s_a + 0x08) = 4.0;  /* inertia */
    *(double *)(s_a + 0x10) = 0.5;  /* restitution */
    *(double *)(s_a + 0x68) = -1.0; /* px */
    *(double *)(s_a + 0x70) = 1.0;  /* pz */
    *(double *)(s_a + 0x78) = 5.0;  /* vx */
    *(double *)(s_a + 0x80) = -3.0; /* vz */

    *(double *)(s_b + 0x00) = 2.0;
    *(double *)(s_b + 0x08) = 4.0;
    *(double *)(s_b + 0x10) = 0.5;
    *(double *)(s_b + 0x68) = 1.0;
    *(double *)(s_b + 0x70) = -1.0;
    *(double *)(s_b + 0x78) = -5.0;
    *(double *)(s_b + 0x80) = 3.0;

    rc = Race_ResolveVehiclePairResponse(s_a, s_b, 0.0, 0.0, 0.0);
    if (rc != 1) {
        return 86;
    }
    if (*(double *)(s_a + 0x1b8) < 5.999 || *(double *)(s_a + 0x1b8) > 6.001) {
        return 87;
    }
    return 0;
}

/* Native game selector, checked against a coordinate/neighbor model. */
#include "lisa_palette_filters.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define PLANE 65536
#define CUBE 262144
static uint8_t actual[2*PLANE], expected[2*PLANE], table[CUBE];
static LisaTexturePaletteColor colors[256];

static void model(uint8_t *src, uint8_t *dst, int width, int height, int stride, int dist)
{
    int x,y,k,i,ch,sum,v,offset[4],carry[3],left,right,upper,lower;
    for (y = 0; y < height; ++y) {
        memset(carry,0,sizeof(carry));
        for (x = 0; x < width; ++x) {
            left = dist ? x-dist : x;
            right = x+(dist ? dist : 1);
            upper = dist ? y-dist : y;
            lower = y+(dist ? dist : 1);
            if (upper < 0) upper = 0;
            if (left < 0) left = 0;
            if (right >= width) right = width-1;
            if (lower >= height) lower = height-1;
            offset[0] = upper*stride+left;
            offset[1] = upper*stride+right;
            offset[2] = lower*stride+left;
            offset[3] = dist && y+dist >= height && x+dist < width ? right : lower*stride+right;
            k = 0;
            for (ch = 0; ch < 3; ++ch) {
                sum = carry[ch]+8;
                for (i = 0; i < 4; ++i)
                    sum += colors[src[offset[i]]].channels[ch];
                carry[ch] = sum < 0 ? 0 : sum > 1023 ? 1023 : sum;
                k = k*64+carry[ch]/16;
            }
            dst[y*stride+x] = table[k];
            for (ch = 0; ch < 3; ++ch) {
                v = carry[ch] - 4*colors[table[k]].channels[ch];
                carry[ch] = v >= 0 ? v/2 : -((-v)/2);
            }
        }
    }
}

int main(void)
{
    static int dimensions[][3] = {{1,1,1},{8,5,13},{9,3,0},{13,7,-15},{256,256,256}};
    static int distance[] = {0,1,2,6};
    int i,j,d,w,h,pitch,s,t,ch,alias,n = 0;
    for (i = 0; i < CUBE; ++i)
        g_lisaRgbPaletteLookup[i] = table[i] = (uint8_t)(31*i + (i>>8) + (i>>11));
    for (i = 0; i < 256; ++i) {
        colors[i].opaque = 219;
        for (ch = 0; ch < 3; ++ch)
            colors[i].channels[ch] = (uint8_t)(17+i*(3+ch)+40*ch);
    }
    for (d = 0; d < 4; ++d) {
        for (j = 0; j < 5; ++j) {
            w = dimensions[j][0]; h = dimensions[j][1]; pitch = dimensions[j][2];
            s = pitch < 0 ? (1-h)*pitch : 0;
            for (alias = 0; alias < 2; ++alias) {
                t = s+(alias ? 0 : PLANE);
                for (i = 0; i < PLANE*2; ++i)
                    actual[i] = expected[i] = (uint8_t)(i*19+(i>>5)*23+43);
                model(expected+s,expected+t,w,h,pitch,distance[d]);
                Lisa_SelectTextureFilter(actual+s,actual+t,w,h,pitch,colors,0xdeadbeef,distance[d]);
                if (memcmp(actual,expected,sizeof(expected))) {
                    printf("filter mismatch %d %d %d\n",distance[d],j,alias);
                    return 181;
                }
                if (memcmp(table,(const void *)g_lisaRgbPaletteLookup,CUBE))
                    return 191;
                ++n;
            }
        }
    }
    printf("filter scenarios %d\n",n);
    return 0;
}

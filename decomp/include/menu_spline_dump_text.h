#ifndef IGNITION_MENU_SPLINE_DUMP_TEXT_H
#define IGNITION_MENU_SPLINE_DUMP_TEXT_H

typedef struct {
    char end[8];
    char node[20];
    char header[32];
    char filename[12];
    char mode[4];
    char test_filename[14];
} MenuSplineDumpText;

extern MenuSplineDumpText g_menuSplineDumpText;
#endif

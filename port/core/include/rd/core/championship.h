#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern const int32_t rd_course_sequence[28];
int32_t rd_finish_points(int32_t rank);
int32_t rd_board_points(int32_t rank);
int32_t rd_advance_round(int32_t stage, int32_t count, const int32_t *places,
                         int32_t *scores, int32_t *order);

#ifdef __cplusplus
}
#endif

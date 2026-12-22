#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    const char *title, *prompt;
} RdBoardText;
typedef struct {
    int badge, name_x, name_width, score_x, score_width;
} RdBoardLayout;
typedef struct {
    int32_t rank, finished;
} RdLeaderEntry;
int32_t rd_update_leader(const RdLeaderEntry *racers, int32_t count, int32_t mode,
                         int32_t prior, int32_t *leader, int32_t *timer);
RdBoardText rd_board_text(unsigned lang, int page, int mode, int network, int qualified, int last);
unsigned rd_ghost_rows(int best_centiseconds, double seconds);
RdBoardLayout rd_board_layout(int points, int pursue);

typedef struct {
    int32_t ranked_players[6], score_work[7];
} RdBoardTotals;
void rd_board_totals(RdBoardTotals *frame, int count, const int32_t *places, const int32_t *scores);

// Rank sorts the caller's scratch totals in descending order.
int rd_results_rank(int driver, int racers, int32_t *totals);
void rd_results_promote(int stage, int32_t *tier, uint32_t *limit, uint32_t *bonus);
void rd_results_step(int *position, int *width, int mode, int finished, int ghost_cs, double seconds);
// The layer is 320x480, with the large prompt stored at pitch 640.
// Bit zero in row_mask selects first place. Position counts down in Pursue.
void rd_results_blit(const uint8_t *layer, uint8_t *screen, const uint8_t *shades,
                     int width, int height, int page, int mode, unsigned row_mask,
                     int position, int reveal_width);
#ifdef __cplusplus
}
#endif

#ifndef SIMCORE_AGENT_VIEW_H
#define SIMCORE_AGENT_VIEW_H

#include "simcore_types.h"

typedef struct {
    uint32_t id;
    int32_t action;
    int32_t col;
    int32_t row;
    int32_t next_col;
    int32_t next_row;
    int32_t dir;
    int32_t progress_milli;
    int32_t segment_milli;
    int32_t moving;
} simcore_agent_view_t;

#endif /* SIMCORE_AGENT_VIEW_H */
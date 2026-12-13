#include "saver_starts.h"

void recordStopRequest(SaverStarts &starts) {
    if (!starts.has_started)
        starts.stop_came_before_first_start = true;
}

bool acceptStart(SaverStarts &starts) {
    bool is_late_first_start =
        !starts.has_started && starts.stop_came_before_first_start;
    starts.has_started = true;
    return !is_late_first_start;
}

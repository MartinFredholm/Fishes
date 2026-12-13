#pragma once

// The saver host can deliver a view's first startAnimation after the
// willstop notification, when the saver is dismissed between creating the
// view and starting it. That start belongs to a session that has ended.
struct SaverStarts {
    bool has_started = false;
    bool stop_came_before_first_start = false;
};

void recordStopRequest(SaverStarts &starts);

bool acceptStart(SaverStarts &starts);

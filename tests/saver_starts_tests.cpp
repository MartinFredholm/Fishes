#include "doctest/doctest.h"

#include "saver_starts.h"

TEST_CASE("a view started before any stop accepts its start") {
    SaverStarts starts;
    CHECK(acceptStart(starts));
}

TEST_CASE("a view stopped before its first start refuses that start") {
    SaverStarts starts;
    recordStopRequest(starts);
    CHECK_FALSE(acceptStart(starts));
}

TEST_CASE("a view whose late first start was refused accepts the restart in "
          "the next session") {
    SaverStarts starts;
    recordStopRequest(starts);
    acceptStart(starts);
    CHECK(acceptStart(starts));
}

TEST_CASE("a view stopped and restarted across sessions accepts every start") {
    SaverStarts starts;
    for (int session = 0; session < 3; ++session) {
        CHECK(acceptStart(starts));
        recordStopRequest(starts);
    }
}

TEST_CASE("several stops before the first start refuse only that start") {
    SaverStarts starts;
    recordStopRequest(starts);
    recordStopRequest(starts);
    CHECK_FALSE(acceptStart(starts));
    CHECK(acceptStart(starts));
}

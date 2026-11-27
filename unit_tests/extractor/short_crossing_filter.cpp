#include "extractor/short_crossing_filter.hpp"

#include <boost/test/unit_test.hpp>

using osrm::extractor::CrossingArc;
using osrm::extractor::FilterShortCrossings;

BOOST_AUTO_TEST_SUITE(short_crossing_filter)

BOOST_AUTO_TEST_CASE(short_section_of_long_road)
{
    // Only the 10m section between the two lane connections survives.
    const std::vector<CrossingArc> arcs{{0, 1, 100.}, {1, 2, 10.}, {2, 3, 100.}};
    const auto keep = FilterShortCrossings(arcs, {1, 2}, {1, 2});
    BOOST_CHECK(!keep[0]);
    BOOST_CHECK(keep[1]);
    BOOST_CHECK(!keep[2]);
}

BOOST_AUTO_TEST_CASE(total_distance_across_shape_nodes_and_way_splits)
{
    const std::vector<CrossingArc> arcs{{0, 1, 20.}, {1, 2, 20.}, {2, 3, 20.}};
    const auto keep = FilterShortCrossings(arcs, {0}, {3});
    BOOST_CHECK(!keep[0] && !keep[1] && !keep[2]);
    const auto short_path = FilterShortCrossings(arcs, {0}, {2});
    BOOST_CHECK(short_path[0] && short_path[1] && !short_path[2]);
}

BOOST_AUTO_TEST_CASE(strict_fifty_metre_limit)
{
    BOOST_CHECK(!FilterShortCrossings({{0, 1, 50.}}, {0}, {1})[0]);
    BOOST_CHECK(!FilterShortCrossings({{0, 1, 50.01}}, {0}, {1})[0]);
    BOOST_CHECK(FilterShortCrossings({{0, 1, 49.99}}, {0}, {1})[0]);
}

BOOST_AUTO_TEST_CASE(directed_entry_and_exit_required)
{
    const std::vector<CrossingArc> arcs{{0, 1, 10.}};
    BOOST_CHECK(!FilterShortCrossings(arcs, {1}, {0})[0]);
    BOOST_CHECK(!FilterShortCrossings(arcs, {}, {1})[0]);
    BOOST_CHECK(!FilterShortCrossings(arcs, {0}, {})[0]);
    BOOST_CHECK(FilterShortCrossings(arcs, {0}, {1})[0]);
}

BOOST_AUTO_TEST_CASE(dead_end_and_return_to_same_junction_are_rejected)
{
    const std::vector<CrossingArc> arcs{
        {0, 1, 5.}, {1, 0, 5.}, {1, 2, 5.}, {2, 1, 5.}, {1, 3, 10.}};
    const auto keep = FilterShortCrossings(arcs, {0}, {0, 3});
    BOOST_CHECK(keep[0] && keep[4]);
    BOOST_CHECK(!keep[1] && !keep[2] && !keep[3]);
    const auto same_end = FilterShortCrossings(arcs, {0}, {0});
    for (const auto accepted : same_end)
        BOOST_CHECK(!accepted);
}

BOOST_AUTO_TEST_CASE(branches_choose_shortest_connection_and_handle_zero_length)
{
    const std::vector<CrossingArc> arcs{
        {0, 1, 0.}, {1, 0, 0.}, {1, 2, 5.}, {0, 2, 20.}, {2, 3, 5.}};
    const auto keep = FilterShortCrossings(arcs, {0}, {2, 3});
    BOOST_CHECK(keep[0] && keep[2] && keep[4]);
    BOOST_CHECK(!keep[1] && !keep[3]);
}

BOOST_AUTO_TEST_CASE(separate_qualifying_crossings_may_join)
{
    const std::vector<CrossingArc> arcs{{0, 1, 30.}, {1, 2, 30.}};
    const auto keep = FilterShortCrossings(arcs, {0, 1, 2}, {0, 1, 2});
    BOOST_CHECK(keep[0] && keep[1]);
}

BOOST_AUTO_TEST_SUITE_END()

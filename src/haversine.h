#ifndef RHODEYROUTES_HAVERSINE_H
#define RHODEYROUTES_HAVERSINE_H

#include <cmath>

#include "graph.h"

namespace rr {

// Great-circle distance in metres between two nodes: A*'s heuristic.
//
// It must NEVER overestimate the real road distance to the goal, or A* can
// return a route that is not the shortest. Two things keep that safe:
//
//   - Edge lengths follow each road's actual curve, so a road is always at
//     least as long as the straight line between its endpoints.
//
// Underestimating slightly costs a little search efficiency and buys
// guaranteed optimality, which is the right trade here.

inline double haversine_m(const Node& a, const Node& b) {
    constexpr double kEarthRadiusM = 6356752.3;  // WGS84 semi-minor axis
    constexpr double kDegToRad = 3.14159265358979323846 / 180.0;

    const double lat1 = a.lat * kDegToRad;
    const double lat2 = b.lat * kDegToRad;
    const double half_dlat = (lat2 - lat1) * 0.5;
    const double half_dlon = (b.lon - a.lon) * kDegToRad * 0.5;

    const double sin_lat = std::sin(half_dlat);
    const double sin_lon = std::sin(half_dlon);
    double h = sin_lat * sin_lat + std::cos(lat1) * std::cos(lat2) * sin_lon * sin_lon;
    if (h > 1.0) h = 1.0;  // guard asin against rounding above 1

    return 2.0 * kEarthRadiusM * std::asin(std::sqrt(h));
}

}  // namespace rr

#endif  // RHODEYROUTES_HAVERSINE_H

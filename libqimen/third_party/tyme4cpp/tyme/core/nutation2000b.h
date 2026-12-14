#pragma once

namespace tyme::nutation2000b {

// IAU 2000B luni-solar + planetary nutation.
// t is Julian centuries of TT since J2000.0.
// Adapted from ERFA eraNut00b (BSD-3-Clause; see licenses/erfa-BSD-3-Clause.txt).
void compute(double t, double& dpsi, double& deps) noexcept;

}  // namespace tyme::nutation2000b

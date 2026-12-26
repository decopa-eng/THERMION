#pragma once
// Original dimensionless offline relaxation model. Not a calibrated plant,
// controller, duty mapping, safety model, or hardware implementation.
// Assumptions: one lumped state, constant equilibrium and positive relaxation
// rate for each interval; normalized state/equilibrium in [0,1]. No delay,
// spatial gradient, switching, sensor error, or physical units inferred.
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace thm::offline_plant {
inline bool unit(double x) noexcept { return std::isfinite(x)&&x>=0.0&&x<=1.0; }
inline bool nonnegative(double x) noexcept { return std::isfinite(x)&&x>=0.0; }
// x'(t)=rate*(equilibrium-x). Inputs are abstract normalized values only.
inline std::optional<double> evolve(double initial,double equilibrium,double rate,double elapsed) noexcept {
    if(!unit(initial)||!unit(equilibrium)||!nonnegative(rate)||rate==0.0||!nonnegative(elapsed))
        return std::nullopt;
    // Avoid multiplication overflow; beyond this threshold the double
    // relaxation fraction rounds to one. Preserve exact zero elapsed.
    if(elapsed==0.0) return initial;
    double const fraction=rate>40.0/elapsed?1.0:-std::expm1(-rate*elapsed);
    return std::lerp(initial,equilibrium,fraction);
}
struct Range { double low,high; };
inline bool unit_range(Range r) noexcept { return unit(r.low)&&unit(r.high)&&r.low<=r.high; }
inline bool positive_range(Range r) noexcept {
    return nonnegative(r.low)&&nonnegative(r.high)&&r.low>0.0&&r.low<=r.high;
}
// Analytic corner envelope for independent parameter ranges under the above
// constant-condition assumptions. Floating-point estimate, not certified
// interval arithmetic or a physical uncertainty bound.
inline std::optional<Range> envelope(Range initial,Range equilibrium,Range rate,double elapsed) noexcept {
    if(!unit_range(initial)||!unit_range(equilibrium)||!positive_range(rate)||!nonnegative(elapsed))
        return std::nullopt;
    Range out{1.0,0.0};
    for(double x:{initial.low,initial.high})
        for(double y:{equilibrium.low,equilibrium.high})
            for(double k:{rate.low,rate.high}){
                auto const z=evolve(x,y,k,elapsed);
                if(!z) return std::nullopt;
                out.low=std::min(out.low,*z);
                out.high=std::max(out.high,*z);
            }
    return out;
}
} // namespace thm::offline_plant

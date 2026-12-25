#include "option.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

double payoff(const Option& opt, double S) {
    if (opt.isCall)
        return std::max(S - opt.K, 0.0);
    return std::max(opt.K - S, 0.0);
}

void checkInputs(const Option& opt) {
    // written as !(x > 0) so that NaN fails too
    if (!(opt.S > 0) || !(opt.K > 0) || !(opt.T > 0) || !(opt.sigma > 0))
        throw std::invalid_argument("spot, strike, expiry and vol must be positive");
    if (!std::isfinite(opt.S + opt.K + opt.T + opt.r + opt.sigma + opt.q))
        throw std::invalid_argument("inputs must be finite");
}

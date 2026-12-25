#pragma once
#include <optional>
#include "option.hpp"

double bsPrice(const Option& opt);
Greeks bsGreeks(const Option& opt);

// Ignores opt.sigma. Empty if no vol between 0 and 500% gives this price.
std::optional<double> impliedVol(Option opt, double marketPrice);

#include "black_scholes.hpp"
#include <cmath>

static double normCdf(double x) {
    return 0.5 * std::erfc(-x / std::sqrt(2.0));
}

static double normPdf(double x) {
    const double pi = std::acos(-1.0);
    return std::exp(-x * x / 2) / std::sqrt(2 * pi);
}

static double calcD1(const Option& o) {
    return (std::log(o.S / o.K) + (o.r - o.q + o.sigma * o.sigma / 2) * o.T)
           / (o.sigma * std::sqrt(o.T));
}

double bsPrice(const Option& o) {
    checkInputs(o);

    double d1 = calcD1(o);
    double d2 = d1 - o.sigma * std::sqrt(o.T);
    double S = o.S * std::exp(-o.q * o.T);
    double K = o.K * std::exp(-o.r * o.T);

    if (o.isCall)
        return S * normCdf(d1) - K * normCdf(d2);
    return K * normCdf(-d2) - S * normCdf(-d1);
}

Greeks bsGreeks(const Option& o) {
    checkInputs(o);

    double sqrtT = std::sqrt(o.T);
    double d1 = calcD1(o);
    double d2 = d1 - o.sigma * sqrtT;
    double divDisc = std::exp(-o.q * o.T);
    double S = o.S * divDisc;
    double K = o.K * std::exp(-o.r * o.T);

    Greeks g;

    // same for calls and puts
    g.gamma = divDisc * normPdf(d1) / (o.S * o.sigma * sqrtT);
    g.vega = S * normPdf(d1) * sqrtT;

    double decay = -S * normPdf(d1) * o.sigma / (2 * sqrtT);
    if (o.isCall) {
        g.delta = divDisc * normCdf(d1);
        g.theta = decay - o.r * K * normCdf(d2) + o.q * S * normCdf(d1);
        g.rho = o.T * K * normCdf(d2);
    } else {
        g.delta = -divDisc * normCdf(-d1);
        g.theta = decay + o.r * K * normCdf(-d2) - o.q * S * normCdf(-d1);
        g.rho = -o.T * K * normCdf(-d2);
    }
    return g;
}

// Newton's method, but fall back to bisection if a step lands outside [lo, hi].
// Plain Newton blows up on deep ITM/OTM options where vega is close to 0.
std::optional<double> impliedVol(Option o, double marketPrice) {
    double lo = 1e-6, hi = 5.0;

    o.sigma = lo;
    if (!(marketPrice > bsPrice(o))) return std::nullopt;
    o.sigma = hi;
    if (!(marketPrice < bsPrice(o))) return std::nullopt;

    o.sigma = 0.2;
    for (int i = 0; i < 200; i++) {
        double diff = bsPrice(o) - marketPrice;
        double vega = bsGreeks(o).vega;

        if (diff > 0) hi = o.sigma;
        else lo = o.sigma;

        double next = o.sigma - diff / vega;
        if (diff != 0 && !(next > lo && next < hi))
            next = (lo + hi) / 2;

        if (diff == 0 || std::abs(next - o.sigma) < 1e-10) {
            // no vega means the price tells us nothing about vol
            if (vega < 1e-8 * o.S) return std::nullopt;
            return o.sigma;
        }
        o.sigma = next;
    }
    return std::nullopt;
}

#pragma once

struct Option {
    bool isCall;
    double S;      // spot
    double K;      // strike
    double T;      // years to expiry
    double r;      // risk-free rate
    double sigma;  // volatility
    double q;      // dividend yield
};

// theta is per year, vega and rho are per 1.00 (not per 1%)
struct Greeks {
    double delta, gamma, theta, vega, rho;
};

double payoff(const Option& opt, double S);
void checkInputs(const Option& opt);

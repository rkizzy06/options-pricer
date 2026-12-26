#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

#include "binomial.hpp"
#include "black_scholes.hpp"

using namespace std;

int passed = 0, failed = 0;

void check(bool ok, const string& name) {
    if (ok) {
        passed++;
    } else {
        failed++;
        printf("FAILED: %s\n", name.c_str());
    }
}

void checkClose(double a, double b, double tol, const string& name) {
    check(fabs(a - b) <= tol, name + " " + to_string(a) + " vs " + to_string(b));
}

// a spread of ITM/OTM, short/long dated, low/high vol
vector<Option> makeOptions() {
    vector<Option> v;
    for (bool call : {true, false})
        for (double K : {80.0, 100.0, 125.0})
            for (double T : {0.1, 1.0, 3.0})
                for (double sigma : {0.1, 0.3, 0.8})
                    for (double q : {0.0, 0.04})
                        v.push_back({call, 100, K, T, 0.05, sigma, q});
    return v;
}

// examples from Hull's textbook
void testHull() {
    checkClose(bsPrice({true, 42, 40, 0.5, 0.10, 0.20, 0}), 4.76, 0.005, "Hull call");
    checkClose(bsPrice({false, 42, 40, 0.5, 0.10, 0.20, 0}), 0.81, 0.005, "Hull put");
    checkClose(treePrice({false, 50, 50, 5.0 / 12, 0.10, 0.40, 0}, true, 5), 4.49, 0.005,
               "Hull 5 step American put");
}

void testParity(Option o) {
    o.isCall = true;
    double call = bsPrice(o);
    o.isCall = false;
    double put = bsPrice(o);
    checkClose(call - put, o.S * exp(-o.q * o.T) - o.K * exp(-o.r * o.T), 1e-10, "parity");
}

// compare the formulas to (f(x+h) - f(x-h)) / 2h
void testGreeks(const Option& o) {
    Greeks g = bsGreeks(o);
    Option a = o, b = o;

    a.S += 0.001; b.S -= 0.001;
    checkClose(g.delta, (bsPrice(a) - bsPrice(b)) / 0.002, 1e-6, "delta");
    checkClose(g.gamma, (bsGreeks(a).delta - bsGreeks(b).delta) / 0.002, 1e-6, "gamma");

    double h = 1e-5;
    a = b = o;
    a.sigma += h; b.sigma -= h;
    checkClose(g.vega, (bsPrice(a) - bsPrice(b)) / (2 * h), 1e-4, "vega");

    a = b = o;
    a.r += h; b.r -= h;
    checkClose(g.rho, (bsPrice(a) - bsPrice(b)) / (2 * h), 1e-4, "rho");

    // theta is minus the derivative in T
    a = b = o;
    a.T += h; b.T -= h;
    checkClose(g.theta, -(bsPrice(a) - bsPrice(b)) / (2 * h), 1e-4, "theta");
}

void testTreeVsBS(const Option& o) {
    checkClose(treePrice(o, false, 2000), bsPrice(o), 0.02, "tree price");

    Greeks t = treeGreeks(o, false, 2000);
    Greeks b = bsGreeks(o);
    checkClose(t.delta, b.delta, 1e-3, "tree delta");
    checkClose(t.gamma, b.gamma, 1e-3, "tree gamma");
    checkClose(t.theta, b.theta, 0.05, "tree theta");
    checkClose(t.vega, b.vega, 0.5, "tree vega");
    checkClose(t.rho, b.rho, 0.5, "tree rho");
}

void testAmerican(const Option& o) {
    double amer = treePrice(o, true, 500);
    double euro = treePrice(o, false, 500);
    check(amer >= euro - 1e-10, "American worth at least European");
    check(amer >= payoff(o, o.S) - 1e-10, "American worth at least intrinsic");

    // never exercise a call early if there's no dividend
    if (o.isCall && o.q == 0)
        checkClose(amer, euro, 1e-10, "American call, no dividend");
}

void testImpliedVol(const Option& o) {
    if (bsGreeks(o).vega < 0.01) return;  // vol can't be recovered
    auto vol = impliedVol(o, bsPrice(o));
    check(vol.has_value(), "implied vol exists");
    if (vol) checkClose(*vol, o.sigma, 1e-8, "implied vol");
}

void testBadInputs() {
    vector<Option> bad = {
        {true, -1, 100, 1, 0.05, 0.2, 0},
        {true, 100, 100, 0, 0.05, 0.2, 0},
        {true, 100, 100, 1, 0.05, 0, 0},
        {true, 100, 100, 1, NAN, 0.2, 0},
    };
    for (const Option& o : bad) {
        bool threw = false;
        try { bsPrice(o); } catch (const invalid_argument&) { threw = true; }
        check(threw, "bad input should throw");
    }

    // rate is huge compared to vol, so p > 1
    bool threw = false;
    try { treePrice({true, 100, 100, 1, 0.5, 0.01, 0}, false, 10); }
    catch (const invalid_argument&) { threw = true; }
    check(threw, "p > 1 should throw");
}

int main() {
    testHull();
    for (const Option& o : makeOptions()) {
        testParity(o);
        testGreeks(o);
        testTreeVsBS(o);
        testAmerican(o);
        testImpliedVol(o);
    }

    // deep ITM put, best to exercise right away
    checkClose(treePrice({false, 20, 100, 1, 0.05, 0.2, 0}, true, 500), 80, 1e-10, "deep ITM put");

    Option o = {true, 100, 100, 1, 0.05, 0.2, 0};
    check(!impliedVol(o, 1), "price too low");
    check(!impliedVol(o, 100), "price too high");

    testBadInputs();

    printf("%d passed, %d failed\n", passed, failed);
    return failed > 0;
}

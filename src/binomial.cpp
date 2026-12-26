#include "binomial.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

// Price plus the first few nodes, which we need for delta, gamma and theta
struct Tree {
    double price;
    double Vu, Vd;         // after 1 step
    double Vuu, Vud, Vdd;  // after 2 steps
    double u, dt;
};

static Tree buildTree(const Option& o, bool american, int n) {
    checkInputs(o);
    if (n < 2) throw std::invalid_argument("need at least 2 steps");

    double dt = o.T / n;
    double u = std::exp(o.sigma * std::sqrt(dt));
    double d = 1 / u;
    double p = (std::exp((o.r - o.q) * dt) - d) / (u - d);
    if (!(p >= 0 && p <= 1))
        throw std::invalid_argument("p is not between 0 and 1, try more steps");

    double disc = std::exp(-o.r * dt);
    double pu = disc * p;
    double pd = disc * (1 - p);

    // Every node's stock price is S * u^k for some k from -n to n.
    // Compute the payoffs once here instead of calling pow() at every node.
    std::vector<double> exercise(2 * n + 1);
    for (int k = -n; k <= n; k++)
        exercise[k + n] = payoff(o, o.S * std::exp(k * o.sigma * std::sqrt(dt)));

    // option values at expiry, j = number of up moves
    std::vector<double> V(n + 1);
    for (int j = 0; j <= n; j++)
        V[j] = exercise[2 * j];

    Tree tree;
    tree.u = u;
    tree.dt = dt;

    // walk back to today
    for (int i = n - 1; i >= 0; i--) {
        // V still holds step i+1 at this point
        if (i == 1) {
            tree.Vdd = V[0];
            tree.Vud = V[1];
            tree.Vuu = V[2];
        }
        if (i == 0) {
            tree.Vd = V[0];
            tree.Vu = V[1];
        }

        for (int j = 0; j <= i; j++) {
            V[j] = pu * V[j + 1] + pd * V[j];
            if (american)
                V[j] = std::max(V[j], exercise[2 * j - i + n]);
        }
    }

    tree.price = V[0];
    if (!std::isfinite(tree.price))
        throw std::runtime_error("tree overflowed, try fewer steps");
    return tree;
}

double treePrice(const Option& o, bool american, int n) {
    return buildTree(o, american, n).price;
}

Greeks treeGreeks(const Option& o, bool american, int n) {
    Tree t = buildTree(o, american, n);

    double Su = o.S * t.u;
    double Sd = o.S / t.u;
    double Suu = Su * t.u;
    double Sdd = Sd / t.u;

    Greeks g;
    g.delta = (t.Vu - t.Vd) / (Su - Sd);

    double deltaUp = (t.Vuu - t.Vud) / (Suu - o.S);
    double deltaDown = (t.Vud - t.Vdd) / (o.S - Sdd);
    g.gamma = (deltaUp - deltaDown) / ((Suu - Sdd) / 2);

    // up then down gets back to S, so only time has changed
    g.theta = (t.Vud - t.price) / (2 * t.dt);

    // The tree doesn't give vega or rho directly, so bump and reprice.
    // Don't make these bumps tiny, the tree price is a bit jagged in sigma.
    Option up = o, down = o;
    double h = std::min(0.01, o.sigma / 2);
    up.sigma += h;
    down.sigma -= h;
    g.vega = (treePrice(up, american, n) - treePrice(down, american, n)) / (2 * h);

    up = down = o;
    h = 0.001;
    up.r += h;
    down.r -= h;
    g.rho = (treePrice(up, american, n) - treePrice(down, american, n)) / (2 * h);

    return g;
}

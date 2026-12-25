#include <cmath>
#include <cstdio>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>

#include "binomial.hpp"
#include "black_scholes.hpp"

using namespace std;

map<string, string> args;

void usage() {
    cout << "pricer price    --type call|put --spot S --strike K --expiry T --rate r --vol v\n"
            "                [--div q] [--style european|american] [--steps n]\n"
            "pricer iv       --type call|put --spot S --strike K --expiry T --rate r --price P [--div q]\n"
            "pricer converge same as price, European only\n\n"
            "Expiry is in years. Rates and vol are decimals (0.05 = 5%).\n";
}

void readArgs(int argc, char** argv) {
    set<string> allowed = {"--type", "--spot", "--strike", "--expiry", "--rate", "--vol",
                           "--div", "--style", "--steps", "--price"};
    for (int i = 2; i < argc; i += 2) {
        string name = argv[i];
        if (!allowed.count(name)) throw invalid_argument("unknown flag " + name);
        if (i + 1 == argc) throw invalid_argument("no value for " + name);
        args[name] = argv[i + 1];
    }
}

double getNumber(const string& name) {
    if (!args.count(name)) throw invalid_argument("missing " + name);
    string s = args[name];
    size_t used = 0;
    double x = 0;
    try {
        x = stod(s, &used);
    } catch (const exception&) {
        used = 0;
    }
    // stod reads "12abc" as 12, so make sure it used the whole string
    if (used == 0 || used != s.size())
        throw invalid_argument(name + " should be a number, got " + s);
    return x;
}

Option getOption() {
    string type = args["--type"];
    if (type != "call" && type != "put") throw invalid_argument("--type must be call or put");

    Option o;
    o.isCall = (type == "call");
    o.S = getNumber("--spot");
    o.K = getNumber("--strike");
    o.T = getNumber("--expiry");
    o.r = getNumber("--rate");
    o.q = args.count("--div") ? getNumber("--div") : 0;
    o.sigma = 0;  // set by whoever needs it
    return o;
}

bool isAmerican() {
    if (!args.count("--style") || args["--style"] == "european") return false;
    if (args["--style"] == "american") return true;
    throw invalid_argument("--style must be european or american");
}

void printRow(const string& name, double price, const Greeks& g) {
    printf("%-22s %10.4f %9.4f %9.4f %10.4f %9.4f %9.4f\n", name.c_str(), price,
           g.delta, g.gamma, g.theta / 365, g.vega / 100, g.rho / 100);
}

void price() {
    Option o = getOption();
    o.sigma = getNumber("--vol");
    bool american = isAmerican();

    double steps = args.count("--steps") ? getNumber("--steps") : 1000;
    if (!(steps >= 2 && steps <= 50000) || steps != floor(steps))
        throw invalid_argument("--steps must be a whole number from 2 to 50000");
    int n = (int)steps;

    printf("%-22s %10s %9s %9s %10s %9s %9s\n", "model", "price", "delta", "gamma",
           "theta/day", "vega/1%", "rho/1%");
    printRow("Black-Scholes (Eur)", bsPrice(o), bsGreeks(o));

    double euro = treePrice(o, false, n);
    printRow("Binomial (Eur)", euro, treeGreeks(o, false, n));

    if (american) {
        double amer = treePrice(o, true, n);
        printRow("Binomial (Amer)", amer, treeGreeks(o, true, n));
        printf("\nEarly exercise premium: %.4f\n", amer - euro);
    }
}

void iv() {
    if (args.count("--vol") || args.count("--style") || args.count("--steps"))
        throw invalid_argument("iv doesn't use --vol, --style or --steps");

    auto vol = impliedVol(getOption(), getNumber("--price"));
    if (!vol) throw runtime_error("no implied vol for that price");
    printf("Implied volatility: %.4f%%\n", *vol * 100);
}

void converge() {
    if (isAmerican()) throw invalid_argument("converge only works for European options");
    Option o = getOption();
    o.sigma = getNumber("--vol");

    double exact = bsPrice(o);
    printf("Black-Scholes: %.6f\n\n", exact);
    printf("%8s %12s %12s %12s\n", "steps", "tree", "error", "error*steps");
    for (int n = 10; n <= 5120; n *= 2) {
        double tree = treePrice(o, false, n);
        double err = tree - exact;
        printf("%8d %12.6f %12.6f %12.4f\n", n, tree, err, err * n);
    }
}

int main(int argc, char** argv) {
    string cmd = argc > 1 ? argv[1] : "help";
    if (cmd == "help" || cmd == "--help" || cmd == "-h") {
        usage();
        return 0;
    }

    try {
        readArgs(argc, argv);
        if (cmd == "price") price();
        else if (cmd == "iv") iv();
        else if (cmd == "converge") converge();
        else throw invalid_argument("unknown command " + cmd);
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << "\nRun 'pricer help' for usage.\n";
        return 1;
    }
    return 0;
}

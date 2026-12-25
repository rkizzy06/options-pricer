# Options Pricer

Prices European and American options in C++17. No outside libraries.

- Black-Scholes: price, Greeks, implied vol (European only)
- Binomial tree (CRR): price and Greeks, European or American

## Build

```
cmake -S . -B build
cmake --build build
./build/tests
```

Or without CMake:

```
c++ -std=c++17 -O3 -Iinclude src/*.cpp -o pricer
```

## Examples

```
$ ./build/pricer price --type put --spot 100 --strike 100 --expiry 1 --rate 0.05 --vol 0.2 --style american

model                       price     delta     gamma  theta/day   vega/1%    rho/1%
Black-Scholes (Eur)        5.5735   -0.3632    0.0188    -0.0045    0.3752   -0.4189
Binomial (Eur)             5.5715   -0.3632    0.0188    -0.0045    0.3751   -0.4189
Binomial (Amer)            6.0896   -0.4111    0.0230    -0.0061    0.3748   -0.3021

Early exercise premium: 0.5181
```

`pricer iv` solves for implied vol. `pricer converge` shows the tree getting closer to
Black-Scholes as you add steps. `pricer help` lists the flags.

## Notes

- Black-Scholes can't handle early exercise, which is why the tree is here. At each node
  the American price is the larger of holding and exercising.
- The tree keeps one array and overwrites it going backwards, so memory is O(n) and time
  is O(n^2).
- Tree delta, gamma and theta come from the first two steps. Vega and rho are bump and
  reprice.
- Implied vol uses Newton's method with bisection as a backup.

## Limitations

- Constant vol and rate
- Continuous dividend yield only, no cash dividends
- Implied vol assumes European exercise

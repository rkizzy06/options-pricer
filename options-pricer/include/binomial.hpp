#pragma once
#include "option.hpp"

// CRR tree with n steps
double treePrice(const Option& opt, bool american, int n);
Greeks treeGreeks(const Option& opt, bool american, int n);

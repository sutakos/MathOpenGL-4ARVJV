#pragma once

#include <cmath>
#include <iostream>

inline int g_failures = 0;

#define CHECK(condition) do { \
    if (!(condition)) { \
        std::cerr << "ECHEC " << __FILE__ << ":" << __LINE__ << " : " #condition "\n"; \
        ++g_failures; \
    } \
} while (0)

#define CHECK_NEAR(a, b, eps) CHECK(std::fabs((a) - (b)) <= (eps))

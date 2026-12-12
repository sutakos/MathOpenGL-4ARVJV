#include "curves/BSpline.h"
#include <cmath>

void BSpline::resetKnots() {
    int n = (int)pts.size() - 1;
    int m = n + degree + 1;          // indices 0..m
    knots.assign(m + 1, 0.0);

    if (!clamped) {
        for (int i = 0; i <= m; ++i) knots[i] = i;   // uniforme
    } else {
        // p+1 fois 0, nœuds internes croissants, p+1 fois max
        for (int i = 0; i <= m; ++i) {
            if (i <= degree)      knots[i] = 0;
            else if (i >= n + 1)  knots[i] = n - degree + 1;
            else                  knots[i] = i - degree;
        }
    }
}

bool BSpline::setKnots(const std::vector<double>& k) {
    if (degree < 1 || pts.size() <= static_cast<size_t>(degree) ||
        k.size() != pts.size() + static_cast<size_t>(degree) + 1) return false;
    for (size_t i = 0; i < k.size(); ++i) {
        if (!std::isfinite(k[i]) || (i > 0 && k[i] < k[i - 1])) return false;
    }
    if (!(k[static_cast<size_t>(degree)] < k[pts.size()])) return false;
    knots = k;
    return true;
}

bool BSpline::setDegree(int p) {
    if (p < 1 || (!pts.empty() && pts.size() <= static_cast<size_t>(p))) return false;
    degree = p;
    resetKnots();
    return true;
}

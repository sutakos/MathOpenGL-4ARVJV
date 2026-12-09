#include "curves/BSpline.h"

void BSpline::resetKnots() {
    int n = (int)pts.size() - 1;
    int m = n + degree + 1;          // indices 0..m
    knots.assign(m + 1, 0.0);

    if (!clamped) {
        for (int i = 0; i <= m; ++i) knots[i] = i;   // uniforme
    } else {
        for (int i = 0; i <= m; ++i) {
            if (i <= degree)      knots[i] = 0;
            else if (i >= n + 1)  knots[i] = n - degree + 1;
            else                  knots[i] = i - degree;
        }
    }
    customKnots = false;
}

// Il faut exactement n+p+2 noeuds, croissants (au sens large)
bool BSpline::setKnots(const std::vector<double>& k) {
    if (k.size() != pts.size() + degree + 1) return false;
    for (size_t i = 1; i < k.size(); ++i)
        if (k[i] < k[i - 1]) return false;
    knots = k;
    customKnots = true;
    return true;
}

// Appelée après tout changement (ajout de point, changement de degré...)
void BSpline::ensureKnots() {
    if (customKnots && knots.size() == pts.size() + degree + 1) return;
    customKnots = false;
    if ((int)pts.size() > degree) resetKnots();
    else knots.clear();
}

// Q3 : un noeud de multiplicité p (t_{i+1} = ... = t_{i+p}) => C(t_{i+1}) = P_i
bool BSpline::interpolatePoint(int i) {
    int n = (int)pts.size() - 1;
    if (!isValid() || i < degree - 1 || i > n) return false;
    double u = knots[i + 1];
    for (int j = 1; j <= degree; ++j) knots[i + j] = u;
    customKnots = true;
    return true;
}
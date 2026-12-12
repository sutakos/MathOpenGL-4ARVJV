#include "curves/NURBS.h"
#include <cmath>

double NURBS::basis(int i, int p, double t) const {
    if (p == 0)
        return (knots[i] <= t && t < knots[i + 1]) ? 1.0 : 0.0;

    double left = 0.0, right = 0.0;
    double d1 = knots[i + p] - knots[i];
    double d2 = knots[i + p + 1] - knots[i + 1];

    if (d1 != 0.0) left  = (t - knots[i]) / d1 * basis(i, p - 1, t);
    if (d2 != 0.0) right = (knots[i + p + 1] - t) / d2 * basis(i + 1, p - 1, t);
    return left + right;   // division par 0 => terme = 0
}

Vec2 NURBS::evaluate(double t) const {
    if (!isValid()) return {0, 0};

    // Cas particulier : t = dernier nœud du domaine (intervalle semi-ouvert)
    double tt = t;
    if (tt >= tMax()) tt = std::nextafter(tMax(), tMin());

    double sx = 0, sy = 0, sw = 0;
    for (size_t i = 0; i < pts.size(); ++i) {
        double b = basis((int)i, degree, tt) * pts[i].w;
        sx += b * pts[i].x;
        sy += b * pts[i].y;
        sw += b;
    }
    if (sw == 0.0) return {0, 0};
    return {sx / sw, sy / sw};
}

std::vector<Vec2> NURBS::sample(int steps) const {
    std::vector<Vec2> out;
    if (!isValid() || steps <= 0) return out;
    for (int s = 0; s <= steps; ++s) {
        double t = tMin() + (tMax() - tMin()) * s / steps;
        out.push_back(evaluate(t));
    }
    return out;
}

#include "curves/BSpline.h"
#include <cmath>

void BSpline::resetKnots() {
    invalidateSampleCache();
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
    invalidateSampleCache();
    return true;
}

bool BSpline::setDegree(int p) {
    if (p < 1 || (!pts.empty() && pts.size() <= static_cast<size_t>(p))) return false;
    degree = p;
    resetKnots();
    return true;
}

void BSpline::invalidateSampleCache() const {
    cacheValid = false;
    cachedSteps = -1;
    cachedSamples.clear();
}

const std::vector<Vec2>& BSpline::sampleCached(int steps) const {
    if (steps <= 0 || !isValid()) {
        invalidateSampleCache();
        return cachedSamples;
    }
    if (!cacheValid || cachedSteps != steps) {
        cachedSamples = NURBS::sample(steps);
        cachedSteps = steps;
        cacheValid = true;
    }
    return cachedSamples;
}

Vec2 BSpline::evaluateInSpan(double t) const {
    if (t >= tMax()) t = std::nextafter(tMax(), tMin());

    int span = -1;
    for (int i = degree; i < static_cast<int>(pts.size()); ++i) {
        if (knots[static_cast<size_t>(i)] <= t && t < knots[static_cast<size_t>(i + 1)]) {
            span = i;
            break;
        }
    }
    if (span < 0) return NURBS::evaluate(t);

    double x = 0.0, y = 0.0, weightSum = 0.0;
    const int first = span - degree;
    for (int i = first; i <= span; ++i) {
        const double weightedBasis = basis(i, degree, t) * pts[static_cast<size_t>(i)].w;
        x += weightedBasis * pts[static_cast<size_t>(i)].x;
        y += weightedBasis * pts[static_cast<size_t>(i)].y;
        weightSum += weightedBasis;
    }
    if (weightSum == 0.0) return {0.0, 0.0};
    return {x / weightSum, y / weightSum};
}

bool BSpline::moveControlPoint(size_t index, double x, double y, int steps) {
    if (index >= pts.size()) return false;

    // If display samples are not ready, make the full cache before changing
    // the point. Subsequent mouse moves can then update the local support.
    if (steps > 0) sampleCached(steps);
    const bool canUpdateLocally = cacheValid && cachedSteps == steps && isValid();
    pts[index].x = x;
    pts[index].y = y;
    if (!canUpdateLocally) {
        invalidateSampleCache();
        return true;
    }

    const double supportStart = knots[index];
    const double supportEnd = knots[index + static_cast<size_t>(degree) + 1];

    const double tMinValue = tMin();
    const double range = tMax() - tMinValue;
    for (int sample = 0; sample <= cachedSteps; ++sample) {
        double t = tMinValue + range * sample / cachedSteps;
        if (t >= tMax()) t = std::nextafter(tMax(), tMinValue);
        if (t >= supportStart && t < supportEnd)
            cachedSamples[static_cast<size_t>(sample)] = evaluateInSpan(t);
    }
    return true;
}

bool BSpline::interpolateControlPoint(size_t index) {
    if (!isValid() || index >= pts.size()) return false;

    // Keep the point's current position as the interpolation target. Search
    // non-empty spans in its support so repeated knots do not leave us with a
    // parameter where this basis function is identically zero.
    const Vec2 target = pts[index];
    const size_t supportBegin = index;
    const size_t supportEnd = index + static_cast<size_t>(degree) + 1;
    double bestCoefficient = 0.0;
    double bestX = 0.0, bestY = 0.0;

    for (size_t span = supportBegin; span < supportEnd; ++span) {
        if (!(knots[span] < knots[span + 1])) continue;
        const double t = knots[span] + (knots[span + 1] - knots[span]) * 0.5;
        const double selectedBasis = basis(static_cast<int>(index), degree, t);
        const double denominator = selectedBasis * pts[index].w;
        if (std::abs(denominator) <= std::abs(bestCoefficient)) continue;

        double otherX = 0.0, otherY = 0.0, totalWeight = denominator;
        for (size_t j = 0; j < pts.size(); ++j) {
            if (j == index) continue;
            const double weightedBasis = basis(static_cast<int>(j), degree, t) * pts[j].w;
            otherX += weightedBasis * pts[j].x;
            otherY += weightedBasis * pts[j].y;
            totalWeight += weightedBasis;
        }
        if (std::abs(totalWeight) < 1e-14) continue;

        const double x = (target.x * totalWeight - otherX) / denominator;
        const double y = (target.y * totalWeight - otherY) / denominator;
        if (!std::isfinite(x) || !std::isfinite(y)) continue;
        bestCoefficient = denominator;
        bestX = x;
        bestY = y;
    }
    if (bestCoefficient == 0.0) return false;
    pts[index].x = bestX;
    pts[index].y = bestY;
    invalidateSampleCache();
    return true;
}

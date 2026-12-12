#pragma once
#include <vector>
#include "curves/NURBS.h"

class BSpline : public NURBS {
public:
    bool clamped = false;   // true => la courbe passe par P_0 et P_n

    void resetKnots() override;
    // Replaces the knot vector only when it matches the current curve.
    bool setKnots(const std::vector<double>& k);
    bool setDegree(int p);
    bool interpolateControlPoint(size_t index);

    // Cached display samples. Moving a control point updates only samples in
    // that basis function's support; each such sample uses at most p+1 bases.
    const std::vector<Vec2>& sampleCached(int steps) const;
    bool moveControlPoint(size_t index, double x, double y, int steps);
    void invalidateSampleCache() const;

private:
    mutable std::vector<Vec2> cachedSamples;
    mutable int cachedSteps = -1;
    mutable bool cacheValid = false;

    Vec2 evaluateInSpan(double t) const;
};

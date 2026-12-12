#pragma once
#include "curves/NURBS.h"

class BSpline : public NURBS {
public:
    bool clamped = false;   // true => la courbe passe par P_0 et P_n

    void resetKnots() override;
    // Replaces the knot vector only when it matches the current curve.
    bool setKnots(const std::vector<double>& k);
    bool setDegree(int p);
};

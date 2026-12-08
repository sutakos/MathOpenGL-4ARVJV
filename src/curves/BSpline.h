#pragma once
#include "curves/NURBS.h"

class BSpline : public NURBS {
public:
    bool clamped = false;   // true => la courbe passe par P_0 et P_n

    void resetKnots() override;
    void setKnots(const std::vector<double>& k) { knots = k; } // non-uniforme
};
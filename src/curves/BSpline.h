#pragma once
#include "curves/NURBS.h"

class BSpline : public NURBS {
public:
    bool clamped = false;       // true => passe par P_0 et P_n
    bool customKnots = false;   // true => vecteur nodal saisi par l'utilisateur

    void resetKnots() override;                          // nodal uniforme
    bool setKnots(const std::vector<double>& k);         // nodal non-uniforme (valide)
    void ensureKnots();                                  // garde le nodal perso s'il est encore valide
    bool interpolatePoint(int i);                        // force la courbe à passer par P_i
};
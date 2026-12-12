#pragma once
#include <cmath>
#include <vector>
#include "math/Vec2.h"

class NURBS {
public:
    virtual ~NURBS() = default;

    std::vector<Vec2> pts;       // points de contrôle P_0..P_n (avec poids)
    std::vector<double> knots;   // vecteur nodal t_0..t_{n+p+1}
    int degree = 3;              // p

    // Évalue C(t) (rationnelle : somme w_i B_i P_i / somme w_i B_i)
    virtual Vec2 evaluate(double t) const;

    // Domaine valide : [t_p, t_{n+1}]
    double tMin() const { return knots[degree]; }
    double tMax() const { return knots[pts.size()]; }

    // Génère la courbe échantillonnée
    std::vector<Vec2> sample(int steps) const;

    // Remet un vecteur nodal valide (uniforme par défaut)
    virtual void resetKnots() = 0;

    bool isValid() const {
        if (degree < 1 || static_cast<int>(pts.size()) <= degree ||
            knots.size() != pts.size() + static_cast<size_t>(degree) + 1) return false;
        for (size_t i = 0; i < knots.size(); ++i) {
            if (!std::isfinite(knots[i]) || (i > 0 && knots[i] < knots[i - 1])) return false;
        }
        return knots[static_cast<size_t>(degree)] < knots[pts.size()];
    }

protected:
    // Base B_{i,p}(t) par récurrence de Cox-de Boor
    double basis(int i, int p, double t) const;
};

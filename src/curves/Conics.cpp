#include "curves/Conics.h"
#include <cmath>

void makeCircle(BSpline& curve, double cx, double cy, double r)
{
    // Un cercle est une ellipse avec a = b = r
    makeEllipse(curve, cx, cy, r, r);
}

void makeEllipse(BSpline& curve, double cx, double cy, double a, double b)
{
    // Poids des 4 coins du carre : sqrt(2)/2
    double wCoin = std::sqrt(2.0) / 2.0;

    // 9 points de controle : le carre autour de l'ellipse, en partant
    // de la droite et en tournant. Le dernier point = le premier (courbe fermee).
    curve.pts.clear();
    curve.pts.push_back(Vec2(cx + a, cy,     1.0));   // milieu droit
    curve.pts.push_back(Vec2(cx + a, cy + b, wCoin)); // coin
    curve.pts.push_back(Vec2(cx,     cy + b, 1.0));   // milieu bas
    curve.pts.push_back(Vec2(cx - a, cy + b, wCoin)); // coin
    curve.pts.push_back(Vec2(cx - a, cy,     1.0));   // milieu gauche
    curve.pts.push_back(Vec2(cx - a, cy - b, wCoin)); // coin
    curve.pts.push_back(Vec2(cx,     cy - b, 1.0));   // milieu haut
    curve.pts.push_back(Vec2(cx + a, cy - b, wCoin)); // coin
    curve.pts.push_back(Vec2(cx + a, cy,     1.0));   // retour au depart

    // Degre 2, et chaque noeud interieur est double : la courbe passe
    // par les 4 points "milieu" (un quart d'ellipse entre deux milieux).
    curve.degree = 2;
    curve.setKnots({ 0.0, 0.0, 0.0, 0.25, 0.25, 0.5, 0.5, 0.75, 0.75, 1.0, 1.0, 1.0 });
}

void makeConicArc(Bezier& curve, Vec2 p0, Vec2 p1, Vec2 p2, double w)
{
    curve.pts.clear();
    curve.pts.push_back(Vec2(p0.x, p0.y, 1.0)); // extremite : poids 1
    curve.pts.push_back(Vec2(p1.x, p1.y, w));   // milieu : poids w
    curve.pts.push_back(Vec2(p2.x, p2.y, 1.0)); // extremite : poids 1

    curve.resetKnots(); // 3 points -> degre 2
}

const char* conicName(double w)
{
    // On compare avec une petite tolerance car 1.1 * ... / 1.1 n'est pas exactement 1
    if (std::fabs(w - 1.0) < 1e-9)
    {
        return "parabole";
    }
    if (w < 1.0)
    {
        return "arc d'ellipse";
    }
    return "hyperbole";
}

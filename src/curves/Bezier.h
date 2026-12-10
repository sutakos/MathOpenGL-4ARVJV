#pragma once

#include <vector>

struct Point
{
    double x;
    double y;
};

class Bezier
{
public:
    std::vector<Point> points; // Points de contrôle (P0 ... Pn)
    int k = 50;                // Résolution (nombre de segments)
    bool closed = false;       // Servira pour la fermeture (Point 9)
    bool Pascal = false;

    Point deCasteljau(double t) const;
    static double getDistance(Point a, Point b);

    std::vector<double> lignePascal(int n) const;
    Point bezierPascal(double t) const;
};

struct Noeud
{
	Bezier curve;
	Noeud* next  = nullptr;
	Noeud* previous = nullptr;
};

extern Noeud* courbeActive;
extern Noeud* tete;

void AddCurves(Bezier Curves);
void DelCurves(Noeud* Curves);
void NextCurve();
void PrevCurve();
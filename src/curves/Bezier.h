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

    // Méthodes déjà fonctionnelles
    Point deCasteljau(double t) const;
    static double getDistance(Point a, Point b);

    // À compléter pour le Point 2.a (Formule directe & Triangle de Pascal)
    std::vector<double> lignePascal(int n) const;
    Point bezierPascal(double t) const;
};
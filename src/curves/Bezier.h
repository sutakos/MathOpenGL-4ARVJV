#pragma once

#include <vector>
#include "Matrice.h"

class Bezier
{
public:
    std::vector<Point> points; // Points de contrôle (P0 ... Pn)
    int k = 50;                // Résolution (nombre de segments)
    bool closed = false;       // Servira pour la fermeture (Point 9)
    bool pascal = false;
	int c = 0;
	int raccord = 0;
	bool fill = false;

    Point de_casteljau(double t) const;
    static double get_distance(Point a, Point b);

    std::vector<double> ligne_pascal(int n) const;
    Point bezier_pascal(double t) const;
    
    Point find_Center() const;
    void transformation(const Matrice& mat);
	void close(int niveau);
	std::vector<Point> discretize() const;
	void raccorder_sur(const Bezier& prev, int niveau);
};

struct noeud
{
	Bezier curve;
	noeud* next  = nullptr;
	noeud* previous = nullptr;
};

extern noeud* courbe_active;
extern noeud* tete;

void add_curves(Bezier curves);
void del_curves();
void next_curve();
void prev_curve();
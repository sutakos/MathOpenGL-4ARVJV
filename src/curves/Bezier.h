#pragma once

#include <vector>
#include "curves/NURBS.h"
#include "curves/Matrice.h"

// Une courbe de Bezier de degre n est une NURBS de degre n dont le vecteur
// nodal vaut [0,...,0, 1,...,1] (n+1 fois chacun). Les points de controle
// sont donc ceux de NURBS (pts, avec un poids w) et le degre suit le nombre
// de points : degree = pts.size() - 1.
class Bezier : public NURBS
{
public:
	int k = 50;                // Resolution (nombre de segments)
	bool closed = false;       // Fermeture de la courbe
	bool pascal = false;       // Methode d'evaluation (false = De Casteljau, true = Pascal)
	int c = 0;                 // Niveau de continuite de fermeture (0..3)
	int raccord = 0;           // Niveau de raccord avec la courbe precedente (0..3)
	bool fill = false;         // Remplissage Scanline

	// A appeler des que le NOMBRE de points change (ajout, suppression,
	// duplication) : met a jour le degre et le vecteur nodal de Bezier.
	void resetKnots() override;

	// C(t) pour t dans [0,1], par De Casteljau ou Pascal selon "pascal".
	// Rationnelle si des poids w != 1 sont utilises.
	Vec2 evaluate(double t) const override;

	Vec2 de_casteljau(double t) const;
	Vec2 bezier_pascal(double t) const;
	static std::vector<double> ligne_pascal(int n);

	static double get_distance(Vec2 a, Vec2 b);

	Vec2 find_Center() const;
	void transformation(const Matrice& mat);
	void close(int niveau);
	std::vector<Vec2> discretize() const;
	void raccorder_sur(const Bezier& prev, int niveau);
};
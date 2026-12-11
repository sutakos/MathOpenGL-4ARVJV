#pragma once

#include "math/Vec2.h"

class Matrice
{
public:
	double m[3][3];

	Matrice();

	Matrice multiplier(const Matrice& autre) const;
	Vec2 appliquer_sur_point(const Vec2& p) const; // conserve le poids w

	static Matrice translation(double tx, double ty);
	static Matrice rotation(double angleRad);
	static Matrice scale(double sx, double sy);
	static Matrice shear(double shx, double shy);
};

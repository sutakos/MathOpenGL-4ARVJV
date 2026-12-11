#pragma once

struct Point
{
	double x;
	double y;
};

class Matrice
{
public:
	double m[3][3];

	Matrice();

	Matrice multiplier(const Matrice& autre) const;
	Point appliquer_sur_point(const Point& p) const;

	static Matrice translation(double tx, double ty);
	static Matrice rotation(double angleRad);
	static Matrice scale(double sx, double sy);
	static Matrice shear(double shx, double shy);
};

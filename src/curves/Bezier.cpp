#include "curves/Bezier.h"
#include <cmath>

// Une Bezier de degre n est la NURBS de degre n dont le vecteur nodal vaut
// [0,...,0, 1,...,1] (n+1 zeros puis n+1 uns).
// A appeler chaque fois que le NOMBRE de points change.
void Bezier::resetKnots()
{
	int n = (int)pts.size() - 1;

	knots.clear();

	if (n < 1)
	{
		// Moins de 2 points : pas de courbe (isValid() renverra false)
		degree = 0;
		return;
	}

	degree = n;

	for (int i = 0; i <= n; ++i)
	{
		knots.push_back(0.0);
	}
	for (int i = 0; i <= n; ++i)
	{
		knots.push_back(1.0);
	}
}

// Redefinit NURBS::evaluate : on calcule le point avec la methode choisie
Vec2 Bezier::evaluate(double t) const
{
	if (pascal)
	{
		return bezier_pascal(t);
	}
	return de_casteljau(t);
}

double Bezier::get_distance(Vec2 a, Vec2 b)
{
    return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
}

// De Casteljau iteratif.
// Pour gerer les poids (NURBS), chaque point P = (x, y) de poids w est
// remplace par le point homogene (w*x, w*y, w). On fait l'algorithme du
// cours sur ces 3 coordonnees, puis on divise par w a la fin.
// Si tous les poids valent 1, c'est exactement l'algorithme du cours.
Vec2 Bezier::de_casteljau(double t) const
{
    if (pts.empty()) return { 0.0, 0.0 };

    std::vector<Vec2> temp;
    for (size_t i = 0; i < pts.size(); ++i)
    {
        Vec2 homogene(pts[i].w * pts[i].x, pts[i].w * pts[i].y, pts[i].w);
        temp.push_back(homogene);
    }

    while (temp.size() > 1)
    {
        std::vector<Vec2> nouveaux_points;
        for (size_t i = 0; i < temp.size() - 1; ++i)
        {
            Vec2 milieu(
                (1.0 - t) * temp[i].x + t * temp[i + 1].x,
                (1.0 - t) * temp[i].y + t * temp[i + 1].y,
                (1.0 - t) * temp[i].w + t * temp[i + 1].w
            );
            nouveaux_points.push_back(milieu);
        }
        temp = nouveaux_points;
    }

    Vec2 resultat = temp[0];
    if (resultat.w == 0.0) return { 0.0, 0.0 };

    // Retour en coordonnees normales : on divise par w
    return Vec2(resultat.x / resultat.w, resultat.y / resultat.w);
}

std::vector<double> Bezier::ligne_pascal(int n)
{
	std::vector<std::vector<double>> triangle(n + 1);

	for (int r = 0; r < n+1; ++r){
		triangle[r].resize(r+1);
		triangle[r][0] = 1;
		triangle[r][r] = 1;
		for (int i = 1; i < r; ++i){
			triangle[r][i] = triangle[r-1][i] + triangle[r-1][i-1];
		}
	}
    return triangle[n];
}

// Formule directe : C(t) = somme( C(n,i) t^i (1-t)^(n-i) w_i P_i ) / somme( C(n,i) t^i (1-t)^(n-i) w_i )
// Si tous les poids valent 1, le denominateur vaut 1.
Vec2 Bezier::bezier_pascal(double t) const
{
	if (pts.empty()) return { 0.0, 0.0 };

	int n = (int)pts.size() - 1;
	std::vector<double> coef = ligne_pascal(n);

	double x = 0.0;
	double y = 0.0;
	double sommePoids = 0.0;

	for (int i = 0; i < n+1; ++i){
		double bernstein = coef[i] * std::pow(t, i) * std::pow(1 - t, n - i);
		double b = bernstein * pts[i].w;

		x += b * pts[i].x;
		y += b * pts[i].y;
		sommePoids += b;
	}

	if (sommePoids == 0.0) return { 0.0, 0.0 };
    return Vec2(x / sommePoids, y / sommePoids);
}

Vec2 Bezier::find_Center() const
{
	if (pts.empty()) return { 0.0, 0.0 };

	double x = 0.0;
	double y = 0.0;
	for (size_t i = 0; i < pts.size(); ++i)
	{
		x += pts[i].x;
		y += pts[i].y;
	}
	x /= pts.size();
	y /= pts.size();

	return { x, y };
}
void Bezier::transformation(const Matrice& mat)
{
	for (size_t i = 0; i < pts.size(); ++i)
	{
		pts[i] = mat.appliquer_sur_point(pts[i]);
	}
}
void Bezier::close(int niveau)
{
	c = niveau;
	closed = (niveau > 0);

	int n = (int)pts.size() - 1;

	if (niveau >= 1 && n >= 2)
	{
		pts[n] = pts[0];
	}
	if (niveau >= 2 && n >= 3)
	{
		pts[n - 1].x = 2.0 * pts[0].x - pts[1].x;
		pts[n - 1].y = 2.0 * pts[0].y - pts[1].y;
	}
	if (niveau >= 3 && n >= 4)
	{
		pts[n - 2].x = pts[2].x - 2.0 * pts[1].x + 2.0 * pts[n - 1].x;
		pts[n - 2].y = pts[2].y - 2.0 * pts[1].y + 2.0 * pts[n - 1].y;
	}
}
std::vector<Vec2> Bezier::discretize() const
{
	std::vector<Vec2> poly;
	if (pts.size() < 2) return poly;

	for (int i = 0; i <= k; ++i)
	{
		double t = (double)i / k;
		poly.push_back(evaluate(t));
	}
	return poly;
}
void Bezier::raccorder_sur(const Bezier& prev, int niveau)
{
	
	raccord = niveau;
	if (niveau <= 0) return;
	int n = (int)prev.pts.size() - 1;
	if (niveau >= 1 && n >= 0 && pts.size() >= 1)
	{
		pts[0] = prev.pts[n];
	}
	if (niveau >= 2 && n >= 1 && pts.size() >= 2)
	{
		pts[1].x = 2.0*(prev.pts[n]).x - prev.pts[n-1].x;
		pts[1].y = 2.0*(prev.pts[n]).y - prev.pts[n-1].y;
	}
	if (niveau >= 3 && n >= 2 && pts.size() >= 3)
	{
		pts[2].x = prev.pts[n-2].x - 4.0*prev.pts[n-1].x + 4.0*prev.pts[n].x;
		pts[2].y = prev.pts[n-2].y - 4.0*prev.pts[n-1].y + 4.0*prev.pts[n].y;
	}
}

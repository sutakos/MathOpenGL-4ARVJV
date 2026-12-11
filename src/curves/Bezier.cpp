#include "Bezier.h"
#include <cmath>

double Bezier::get_distance(Point a, Point b)
{
    return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
}

Point Bezier::de_casteljau(double t) const
{
    if (points.empty()) return { 0.0, 0.0 };

    std::vector<Point> temp = points;
    while (temp.size() > 1)
    {
        std::vector<Point> nouveaux_points;
        for (size_t i = 0; i < temp.size() - 1; ++i)
        {
            nouveaux_points.push_back({
                (1.0 - t) * temp[i].x + t * temp[i + 1].x,
                (1.0 - t) * temp[i].y + t * temp[i + 1].y
            });
        }
        temp = nouveaux_points;
    }
    return temp[0];
}

std::vector<double> Bezier::ligne_pascal(int n) const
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

Point Bezier::bezier_pascal(double t) const
{
	if (points.empty()) return { 0.0, 0.0 };

	int n = points.size() -1;
	std::vector<double> coef = ligne_pascal(n);

	double x = 0.0, y = 0.0;
	for (int i = 0; i < n+1; ++i){
		double w = coef[i] * std::pow(t,i) * std::pow(1 - t, n - i);
		
		x += w * points[i].x;
		y += w * points[i].y;
	}

    return { x, y };
}

void add_curves(Bezier Curves)
{
	noeud* NewNode = new noeud;
	NewNode->curve = Curves;
	if(courbe_active)
	{
		NewNode->previous = courbe_active;
		courbe_active->next = NewNode;
	}
	
	if (tete == nullptr)
	{
		tete = NewNode;
	}
	courbe_active = NewNode;
}
void del_curves()
{
	if (!courbe_active) return;
	
	noeud* Curves = courbe_active;
	if (Curves->next != nullptr)
	{
		Curves->next->previous = Curves->previous;
		next_curve();
	}else
	{
		prev_curve();
		if (Curves->previous == nullptr) courbe_active = nullptr;
	}
	
	if (Curves->previous != nullptr)
	{
		Curves->previous->next = Curves->next;
	}
	else
	{
		tete = Curves->next;
	}
	
	delete Curves;
}
void next_curve()
{
	if (!courbe_active) return;
	if (courbe_active->next != nullptr)
	{
		courbe_active = courbe_active->next;
	}
}
void prev_curve()
{
	if (!courbe_active) return;
	if (courbe_active->previous != nullptr)
	{
		courbe_active = courbe_active->previous;
	}
}
Point Bezier::find_Center() const
{
	if (points.empty()) return { 0.0, 0.0 };
	
	double x = 0.0;
	double y = 0.0;
	for (size_t i = 0; i < points.size(); ++i)
	{
		x += points[i].x;
		y += points[i].y;
	}
	x /= points.size();
	y /= points.size();

	return { x, y };
}
void Bezier::transformation(const Matrice& mat)
{
	for (size_t i = 0; i < points.size(); ++i)
	{
		points[i] = mat.appliquer_sur_point(points[i]);
	}
}
void Bezier::close(int niveau)
{
	c = niveau;
	closed = (niveau > 0);

	int n = (int)points.size() - 1;

	if (niveau >= 1 && n >= 2)
	{
		points[n] = points[0];
	}
	if (niveau >= 2 && n >= 3)
	{
		points[n - 1].x = 2.0 * points[0].x - points[1].x;
		points[n - 1].y = 2.0 * points[0].y - points[1].y;
	}
	if (niveau >= 3 && n >= 4)
	{
		points[n - 2].x = points[2].x - 2.0 * points[1].x + 2.0 * points[n - 1].x;
		points[n - 2].y = points[2].y - 2.0 * points[1].y + 2.0 * points[n - 1].y;
	}
}
std::vector<Point> Bezier::discretize() const
{
	std::vector<Point> poly;
	if (points.size() < 2) return poly;

	for (int i = 0; i <= k; ++i)
	{
		double t = (double)i / k;
		poly.push_back(pascal ? bezier_pascal(t) : de_casteljau(t));
	}
	return poly;
}
void Bezier::raccorder_sur(const Bezier& prev, int niveau)
{
	
	raccord = niveau;
	if (niveau <= 0) return;
	int n = (int)prev.points.size() - 1;
	if (niveau >= 1 && n >= 0 && points.size() >= 1)
	{
		points[0] = prev.points[n];
	}
	if (niveau >= 2 && n >= 1 && points.size() >= 2)
	{
		points[1].x = 2.0*(prev.points[n]).x - prev.points[n-1].x;
		points[1].y = 2.0*(prev.points[n]).y - prev.points[n-1].y;
	}
	if (niveau >= 3 && n >= 2 && points.size() >= 3)
	{
		points[2].x = prev.points[n-2].x - 4.0*prev.points[n-1].x + 4.0*prev.points[n].x;
		points[2].y = prev.points[n-2].y - 4.0*prev.points[n-1].y + 4.0*prev.points[n].y;
	}
}
#include "Bezier.h"
#include <cmath>

double Bezier::getDistance(Point a, Point b)
{
    return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
}

Point Bezier::deCasteljau(double t) const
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

std::vector<double> Bezier::lignePascal(int n) const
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

Point Bezier::bezierPascal(double t) const
{
	if (points.empty()) return { 0.0, 0.0 };

	int n = points.size() -1;
	std::vector<double> coef = lignePascal(n);

	double x = 0.0, y = 0.0;
	for (int i = 0; i < n+1; ++i){
		double w = coef[i] * std::pow(t,i) * std::pow(1 - t, n - i);
		
		x += w * points[i].x;
		y += w * points[i].y;
	}

    return { x, y };
}

void AddCurves(Bezier Curves)
{
	Noeud* NewNode = new Noeud;
	NewNode->curve = Curves;
	if(courbeActive)
	{
		NewNode->previous = courbeActive;
		courbeActive->next = NewNode;
	}
	
	if (tete == nullptr)
	{
		tete = NewNode;
	}
	courbeActive = &NewNode;
}
void DelCurves()
{
	if (!courbeActive) return;
	
	Noeud* Curves = courbeActive;
	if (Curves->next != nullptr)
	{
		Curves->next->previous = Curves->previous;
		NextCurve();
	}else
	{
		PrevCurve();
		if (Curves->previous == nullptr) courbeActive = nullptr;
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
void NextCurve()
{
	if (!courbeActive) return;
	if (courbeActive->next != nullptr)
	{
		courbeActive = courbeActive->next;
	}
}
void PrevCurve()
{
	if (!courbeActive) return;
	if (courbeActive->previous != nullptr)
	{
		courbeActive = courbeActive->previous;
	}
}
Point Bezier::findCenter() const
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
void Bezier::Transformation(const Matrice& Mat)
{
	for (size_t i = 0; i < points.size(); ++i)
	{
		point[i] = Mat.appliquerSurPoint(points[i]);
	}
}
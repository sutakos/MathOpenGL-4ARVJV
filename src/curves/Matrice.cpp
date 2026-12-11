#include <cmath>
#include "Matrice.h"

Matrice::Matrice()
{
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            m[i][j] = (i == j) ? 1.0 : 0.0;
}

Matrice Matrice::multiplier(const Matrice& autre) const
{
    Matrice t;
    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            double v = 0.0;
            for (int k = 0; k < 3; k++)
            {
                v += m[i][k] * autre.m[k][j];
            }
            t.m[i][j] = v;
        }
    }
    
    return t;
}
Vec2 Matrice::appliquer_sur_point(const Vec2& p) const
{
    Vec2 res = p; // garde le poids w (NURBS)
    
    res.x = m[0][0] * p.x + m[0][1] * p.y + m[0][2];
    res.y = m[1][0] * p.x + m[1][1] * p.y + m[1][2];
    
    return res;
    
}
Matrice Matrice::translation(double tx, double ty)
{
    Matrice t;
    
    t.m[0][2] = tx;
    t.m[1][2] = ty;
    
    return t;
}
Matrice Matrice::rotation(double angleRad)
{
    Matrice t;
    t.m[0][0] = std::cos(angleRad);
    t.m[0][1] = -std::sin(angleRad);
    t.m[1][0] = std::sin(angleRad);
    t.m[1][1] = std::cos(angleRad);
    return t;
}
Matrice Matrice::scale(double sx, double sy)
{
    Matrice t;
    t.m[0][0] = sx;
    t.m[1][1] = sy;
    return t;
}
Matrice Matrice::shear(double shx, double shy)
{
    Matrice t;
    t.m[0][1] = shx;
    t.m[1][0] = shy;
    return t;
}
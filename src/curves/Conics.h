#pragma once

#include "curves/BSpline.h"
#include "curves/Bezier.h"

// Partie 2 - Q7 : coniques exactes grace aux poids des NURBS.

// Cercle complet : NURBS de degre 2, 9 points (les 4 coins du carre ont un
// poids sqrt(2)/2) et vecteur nodal {0,0,0, 1/4,1/4, 1/2,1/2, 3/4,3/4, 1,1,1}.
void makeCircle(BSpline& curve, double cx, double cy, double r);

// Ellipse : le meme cercle etire de a en x et de b en y.
// (une transformation affine des points de controle garde les poids)
void makeEllipse(BSpline& curve, double cx, double cy, double a, double b);

// Arc de conique : Bezier de degre 2 (3 points), poids 1 aux extremites
// et poids w au point du milieu :
//   w < 1 -> arc d'ellipse,  w = 1 -> parabole,  w > 1 -> hyperbole
void makeConicArc(Bezier& curve, Vec2 p0, Vec2 p1, Vec2 p2, double w);

// Nom de la conique obtenue avec le poids w du point du milieu
const char* conicName(double w);

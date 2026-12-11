#pragma once
struct Vec2 {
    double x = 0, y = 0, w = 1;   // w = poids (NURBS)
    Vec2() = default;
    Vec2(double x, double y, double w = 1.0) : x(x), y(y), w(w) {}
};
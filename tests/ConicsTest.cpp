#include <cmath>
#include <string>

#include "TestUtils.h"
#include "curves/Conics.h"

int main() {
    // Ellipse : chaque point verifie ((x-cx)/a)^2 + ((y-cy)/b)^2 = 1
    BSpline ellipse;
    makeEllipse(ellipse, 400.0, 300.0, 250.0, 120.0);
    CHECK(ellipse.isValid());
    for (int s = 0; s <= 1000; ++s) {
        const double t = ellipse.tMin() + (ellipse.tMax() - ellipse.tMin()) * s / 1000;
        const Vec2 p = ellipse.evaluate(t);
        const double u = (p.x - 400.0) / 250.0;
        const double v = (p.y - 300.0) / 120.0;
        CHECK_NEAR(u * u + v * v, 1.0, 1e-9);
    }

    // Cercle : distance au centre = rayon
    BSpline circle;
    makeCircle(circle, 0.0, 0.0, 150.0);
    for (int s = 0; s <= 1000; ++s) {
        const double t = circle.tMin() + (circle.tMax() - circle.tMin()) * s / 1000;
        const Vec2 p = circle.evaluate(t);
        CHECK_NEAR(std::hypot(p.x, p.y), 150.0, 1e-7);
    }

    // Parabole (w = 1) : avec P0=(-1,1), P1=(0,-1), P2=(1,1) on obtient y = x^2
    Bezier arc;
    makeConicArc(arc, {-1.0, 1.0}, {0.0, -1.0}, {1.0, 1.0}, 1.0);
    CHECK(arc.degree == 2);
    for (int s = 0; s <= 200; ++s) {
        const Vec2 p = arc.evaluate(s / 200.0);
        CHECK_NEAR(p.y, p.x * p.x, 1e-9);
    }

    // Plus le poids du milieu est grand, plus la courbe s'approche de P1 = (0,-1)
    makeConicArc(arc, {-1.0, 1.0}, {0.0, -1.0}, {1.0, 1.0}, 0.5);
    const double yEllipse = arc.evaluate(0.5).y;
    makeConicArc(arc, {-1.0, 1.0}, {0.0, -1.0}, {1.0, 1.0}, 1.0);
    const double yParabole = arc.evaluate(0.5).y;
    makeConicArc(arc, {-1.0, 1.0}, {0.0, -1.0}, {1.0, 1.0}, 3.0);
    const double yHyperbole = arc.evaluate(0.5).y;
    CHECK(yEllipse > yParabole);
    CHECK(yParabole > yHyperbole);

    CHECK(std::string(conicName(0.5)) == "arc d'ellipse");
    CHECK(std::string(conicName(1.0)) == "parabole");
    CHECK(std::string(conicName(3.0)) == "hyperbole");

    return g_failures != 0;
}

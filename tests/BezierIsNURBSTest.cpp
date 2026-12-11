#include "TestUtils.h"
#include "curves/Bezier.h"

// Une Bezier doit donner la meme courbe que la NURBS de meme degre
// (vecteur nodal [0..0,1..1]) calculee par Cox-de Boor dans la classe mere.
int main() {
    Bezier curve;
    curve.pts = {
        Vec2(0.0, 0.0), Vec2(1.0, 3.0), Vec2(4.0, 2.0),
        Vec2(5.0, -1.0), Vec2(7.0, 1.5)
    };
    curve.resetKnots();

    CHECK(curve.degree == 4);
    CHECK(curve.isValid());
    CHECK(curve.knots.size() == curve.pts.size() + curve.degree + 1);

    // Avec des poids quelconques pour tester aussi le cas rationnel
    for (int pass = 0; pass < 2; ++pass) {
        if (pass == 1) {
            curve.pts[1].w = 2.5;
            curve.pts[3].w = 0.4;
        }

        const int sampleCount = 200;
        for (int sample = 0; sample <= sampleCount; ++sample) {
            const double t = static_cast<double>(sample) / sampleCount;
            const Vec2 coxDeBoor = curve.NURBS::evaluate(t);

            curve.pascal = false;
            const Vec2 casteljau = curve.evaluate(t);
            curve.pascal = true;
            const Vec2 pascal = curve.evaluate(t);

            CHECK_NEAR(casteljau.x, coxDeBoor.x, 1e-8);
            CHECK_NEAR(casteljau.y, coxDeBoor.y, 1e-8);
            CHECK_NEAR(pascal.x, coxDeBoor.x, 1e-8);
            CHECK_NEAR(pascal.y, coxDeBoor.y, 1e-8);
        }
    }

    // Le degre suit le nombre de points
    curve.pts.push_back(Vec2(9.0, 0.0));
    curve.resetKnots();
    CHECK(curve.degree == 5);
    CHECK(curve.isValid());

    curve.pts.resize(1);
    curve.resetKnots();
    CHECK(!curve.isValid());

    return g_failures != 0;
}

#include <cmath>

#include "TestUtils.h"
#include "curves/BSpline.h"

int main() {
    const double diagonalWeight = std::sqrt(0.5);

    BSpline circle;
    circle.degree = 2;
    circle.pts = {
        Vec2( 1.0,  0.0, 1.0),
        Vec2( 1.0,  1.0, diagonalWeight),
        Vec2( 0.0,  1.0, 1.0),
        Vec2(-1.0,  1.0, diagonalWeight),
        Vec2(-1.0,  0.0, 1.0),
        Vec2(-1.0, -1.0, diagonalWeight),
        Vec2( 0.0, -1.0, 1.0),
        Vec2( 1.0, -1.0, diagonalWeight),
        Vec2( 1.0,  0.0, 1.0)
    };
    circle.setKnots({
        0.0, 0.0, 0.0,
        0.25, 0.25,
        0.5, 0.5,
        0.75, 0.75,
        1.0, 1.0, 1.0
    });

    CHECK(circle.isValid());

    const int sampleCount = 1000;
    for (int sample = 0; sample <= sampleCount; ++sample) {
        const double t = circle.tMin() +
            (circle.tMax() - circle.tMin()) * sample / sampleCount;
        const Vec2 point = circle.evaluate(t);
        const double radius = std::hypot(point.x, point.y);
        CHECK_NEAR(radius, 1.0, 1e-9);
    }

    return g_failures != 0;
}

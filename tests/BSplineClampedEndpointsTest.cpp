#include "TestUtils.h"
#include "curves/BSpline.h"

int main() {
    BSpline curve;
    curve.degree = 3;
    curve.clamped = true;

    for (int i = 0; i < 7; ++i) {
        curve.pts.emplace_back(30.0 * i, 20.0 * i * i - 15.0 * i, 1.0);
    }
    curve.resetKnots();

    CHECK(curve.isValid());

    const Vec2 start = curve.evaluate(curve.tMin());
    const Vec2 end = curve.evaluate(curve.tMax());

    CHECK_NEAR(start.x, curve.pts.front().x, 1e-9);
    CHECK_NEAR(start.y, curve.pts.front().y, 1e-9);
    CHECK_NEAR(end.x, curve.pts.back().x, 1e-8);
    CHECK_NEAR(end.y, curve.pts.back().y, 1e-8);

    return g_failures != 0;
}

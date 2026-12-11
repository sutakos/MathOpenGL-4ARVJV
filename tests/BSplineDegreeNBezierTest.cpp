#include <vector>

#include "TestUtils.h"
#include "curves/BSpline.h"

Vec2 evaluateBezierByDeCasteljau(const std::vector<Vec2>& controls, double t) {
    std::vector<Vec2> work = controls;
    const int degree = static_cast<int>(work.size()) - 1;

    for (int level = 1; level <= degree; ++level) {
        for (int i = 0; i <= degree - level; ++i) {
            work[i].x = (1.0 - t) * work[i].x + t * work[i + 1].x;
            work[i].y = (1.0 - t) * work[i].y + t * work[i + 1].y;
        }
    }

    return work.front();
}

int main() {
    const std::vector<Vec2> controls = {
        Vec2(0.0, 0.0), Vec2(1.0, 3.0), Vec2(4.0, 2.0), Vec2(5.0, -1.0)
    };

    BSpline curve;
    curve.degree = 3;
    curve.clamped = true;
    curve.pts = controls;
    curve.resetKnots();

    CHECK(curve.isValid());
    CHECK(static_cast<int>(curve.pts.size()) == curve.degree + 1);

    const int sampleCount = 200;
    for (int sample = 0; sample <= sampleCount; ++sample) {
        const double t = static_cast<double>(sample) / sampleCount;
        const Vec2 splinePoint = curve.evaluate(t);
        const Vec2 bezierPoint = evaluateBezierByDeCasteljau(controls, t);

        CHECK_NEAR(splinePoint.x, bezierPoint.x, 1e-8);
        CHECK_NEAR(splinePoint.y, bezierPoint.y, 1e-8);
    }

    return g_failures != 0;
}

#include "TestUtils.h"
#include "curves/BSpline.h"

class BSplineBasisAccess : public BSpline {
public:
    double basisValue(int i, int p, double t) const {
        return basis(i, p, t);
    }
};

int main() {
    BSplineBasisAccess curve;
    curve.degree = 3;
    curve.clamped = true;

    for (int i = 0; i < 9; ++i) {
        curve.pts.emplace_back(17.0 * i, 35.0 * (i % 3) - 4.0 * i, 1.0);
    }
    curve.resetKnots();

    CHECK(curve.isValid());

    const int sampleCount = 200;
    const double tMin = curve.tMin();
    const double tMax = curve.tMax();

    for (int sample = 0; sample < sampleCount; ++sample) {
        const double t = tMin + (tMax - tMin) * (sample + 0.5) / sampleCount;
        double expectedX = 0.0;
        double expectedY = 0.0;

        for (int i = 0; i < static_cast<int>(curve.pts.size()); ++i) {
            const double basis = curve.basisValue(i, curve.degree, t);
            expectedX += basis * curve.pts[i].x;
            expectedY += basis * curve.pts[i].y;
        }

        const Vec2 actual = curve.evaluate(t);
        CHECK_NEAR(actual.x, expectedX, 1e-9);
        CHECK_NEAR(actual.y, expectedY, 1e-9);
    }

    return g_failures != 0;
}

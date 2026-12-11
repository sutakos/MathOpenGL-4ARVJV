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
    curve.degree = 2;
    curve.pts = {
        Vec2(0.0, 0.0), Vec2(1.0, 2.0), Vec2(2.0, 1.0),
        Vec2(3.0, 3.0), Vec2(4.0, 0.0), Vec2(5.0, 2.0)
    };
    curve.setKnots({0.0, 0.0, 0.0, 0.3, 0.3, 0.7, 1.0, 1.0, 1.0});

    CHECK(curve.isValid());

    const int sampleCount = 1000;
    const double tMin = curve.tMin();
    const double tMax = curve.tMax();

    for (int sample = 0; sample <= sampleCount; ++sample) {
        const double t = tMin + (tMax - tMin) * sample / sampleCount;
        const Vec2 point = curve.evaluate(t);

        CHECK(std::isfinite(point.x));
        CHECK(std::isfinite(point.y));

        for (int i = 0; i < static_cast<int>(curve.pts.size()); ++i) {
            CHECK(std::isfinite(curve.basisValue(i, curve.degree, t)));
        }
    }

    return g_failures != 0;
}

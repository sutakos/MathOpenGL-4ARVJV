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
    curve.clamped = false;

    for (int i = 0; i < 8; ++i) {
        curve.pts.emplace_back(20.0 * i, 10.0 * i * i, 1.0);
    }
    curve.resetKnots();

    CHECK(curve.isValid());

    const int sampleCount = 200;
    const double tMin = curve.tMin();
    const double tMax = curve.tMax();

    for (int sample = 0; sample < sampleCount; ++sample) {
        const double t = tMin + (tMax - tMin) * (sample + 0.5) / sampleCount;
        double sum = 0.0;

        for (int i = 0; i < static_cast<int>(curve.pts.size()); ++i) {
            sum += curve.basisValue(i, curve.degree, t);
        }

        CHECK_NEAR(sum, 1.0, 1e-9);
    }

    return g_failures != 0;
}

#include "TestUtils.h"
#include "curves/BSpline.h"

int main() {
    BSpline before;
    before.degree = 3;
    before.clamped = false;

    for (int i = 0; i < 20; ++i) {
        before.pts.emplace_back(35.0 + 28.0 * i, 30.0 * (i % 5) + 3.0 * i, 1.0);
    }
    before.resetKnots();

    BSpline after;
    after.degree = before.degree;
    after.clamped = before.clamped;
    after.pts = before.pts;
    after.setKnots(before.knots);

    CHECK(before.isValid());
    CHECK(after.isValid());

    const int controlIndex = 10;
    const int degree = before.degree;
    const double supportStart = before.knots[controlIndex];
    const double supportEnd = before.knots[controlIndex + degree + 1];
    const int sampleCount = 5000;
    const double tolerance = 1e-9;

    after.pts[controlIndex].y += 5.0;

    bool changedInside = false;
    int checkedOutside = 0;

    for (int sample = 0; sample <= sampleCount; ++sample) {
        const double t = before.tMin() +
            (before.tMax() - before.tMin()) * sample / sampleCount;
        const Vec2 pointBefore = before.evaluate(t);
        const Vec2 pointAfter = after.evaluate(t);
        const double difference = std::hypot(
            pointAfter.x - pointBefore.x,
            pointAfter.y - pointBefore.y);

        if (t < supportStart || t > supportEnd) {
            ++checkedOutside;
            CHECK_NEAR(difference, 0.0, tolerance);
        } else if (difference > tolerance) {
            changedInside = true;
        }
    }

    CHECK(checkedOutside > 0);
    CHECK(changedInside);
    return g_failures != 0;
}

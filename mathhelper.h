/* Author: BAIRAC MIHAI */

#ifndef MATHHELPER_H
#define MATHHELPER_H

static constexpr float PI = 3.141592653589793f;

#define DEG2RAD(x) (x * PI / 180.0)
#define RAD2DEG(x) (x * 180.0f / PI)

namespace PhysicsConstants
{
static const float kG = 9.81f; // gravitational constant
static const float kEarthRadius = 6360010.0f; // meters
static const float kWaterDensity = 1.0f; // 1g/cm^3
}

#endif // MATHHELPER_H

/* ISO functions native libm lacks. No signed zero exists, so copysign(x, y) sees
   y == 0 as positive. */

#include <math.h>

double copysign(double magnitude, double sign) {
  magnitude = fabs(magnitude);
  return sign < 0 ? -magnitude : magnitude;
}

double trunc(double value) {
  double whole;
  (void)modf(value, &whole);
  return whole;
}

double round(double value) {
  double whole;
  const double fraction = modf(value, &whole);
  if (fraction >= 0.5) return whole + 1;
  if (fraction <= -0.5) return whole - 1;
  return whole;
}

/* Subtract y scaled by powers of 2, which stays exact, unlike x - y * trunc(x / y)
   for a large quotient. The result has the sign of x. */
double fmod(double x, double y) {
  int x_exponent;
  int y_exponent;
  double remainder = fabs(x);
  const double divisor = fabs(y);
  if (divisor == 0) return 0;
  while (remainder >= divisor) {
    (void)frexp(remainder, &x_exponent);
    (void)frexp(divisor, &y_exponent);
    double step = ldexp(divisor, x_exponent - y_exponent);
    if (step > remainder) step = ldexp(step, -1);
    remainder -= step;
  }
  return x < 0 ? -remainder : remainder;
}

/* Native F and D formats: no infinity, no NaN, no signed zero. */
#ifndef _COMPAT_MATH_H_
#define _COMPAT_MATH_H_

#define HUGE 1.701411733192644270e38
#define HUGE_VAL HUGE
#define LOGHUGE 39
#define M_E 2.7182818284590452354
#define M_PI 3.14159265358979323846
#define M_PI_2 1.57079632679489661923
#define M_SQRT2 1.41421356237309504880

/* Each evaluates its argument once, as the function forms would. */
#define isfinite(x) ((void)(x), 1)
#define isinf(x) ((void)(x), 0)
#define isnan(x) ((void)(x), 0)
#define signbit(x) ((x) < 0)

double acos(double);
double asin(double);
double atan(double);
double atan2(double, double);
double ceil(double);
double copysign(double, double);
double cos(double);
double cosh(double);
double exp(double);
double fabs(double);
double floor(double);
double fmod(double, double);
double frexp(double, int *);
double hypot(double, double);
double ldexp(double, int);
double log(double);
double log10(double);
double modf(double, double *);
double pow(double, double);
double round(double);
double sin(double);
double sinh(double);
double sqrt(double);
double tan(double);
double tanh(double);
double trunc(double);

#endif

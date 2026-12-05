#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "contracts.h"

float sin_integral(float a, float b, float e) {
if (e <= 0.0f) return 0.0f;
double lo = a, hi = b, sign = 1.0;
if (lo > hi) { double t = lo; lo = hi; hi = t; sign = -1.0; }

long long n = (long long)((hi - lo) / e);
double sum = 0.0;
for (long long i = 0; i < n; i++) {
double x = lo + (double)i * e;
sum += (sin(x) + sin(x + e)) / 2.0 * e;
}

double x = lo + (double)n * e;
if (x < hi) sum += (sin(x) + sin(hi)) / 2.0 * (hi - x);
return (float)(sign * sum);
}

char *convert(int x) {
char buf[50];
int pos = sizeof(buf) - 1;
buf[pos] = '\0';
long long v = x;
int neg = v < 0;
if (neg) v = -v;
if (v == 0) buf[--pos] = '0';
while (v > 0) {
buf[--pos] = (char)('0' + v % 3);
v /= 3;
}
if (neg) buf[--pos] = '-';
return strdup(buf + pos);
}

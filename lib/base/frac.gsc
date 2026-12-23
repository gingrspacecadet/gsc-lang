let frac = struct {
    int numer;
    int denom;
};

operator 0 / 1 = func frac (int a, int b) { frac(a, b) }
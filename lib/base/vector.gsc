let Vector = func type (Int $N, type $T = Frac) {
    T[N]
}

@glyph(||0||)
operator ∥0∥ = func T (Vector(N, T) v, Int $N, type $T) {
    √(+/v²)
}

operator 0^ = func Vector(N, T) (Vector(N, T) v: +/v != 0, Int $N, type $T) {
    v / ∥v∥
}

@glyph(0*1)
operator 0 ⋅ 1 = func T (Vector(N, T) v1, Vector(N, T) v2, Int $N, type $T) {
    +/(v1 * v2)
}
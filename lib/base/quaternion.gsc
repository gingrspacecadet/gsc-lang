let Quaternion = func type (type $T = Frac) {
    struct {
        T w;
        Vector(3, T) v;
    }
}

@glyph(0-)
operator 0‾ = func Quaternion(T) (Quaternion(T) q, type $T) {
    Quaternion(T)(q.w, -q.v)
}

@glyph(||0||)
operator ∥0∥ = func T (Quaternion(T) q, type $T) {
    √(q.w² + q.v ⋅ q.v)
}

let Quaternion = func Quaternion (Vector(3, T) v, type $T) {
    Quaternion(T)(0, v)
}

let Quaternion = func Quaternion (T theta, Vector(3, T) axis, type $T) {
    Quaternion(T)(cos(theta / 2), axis^ * sin(theta / 2))
}

let rotate = func Vector(3, T) (Vector(3, T) v, Quaternion(T) q: == ∥q∥, type $T) {
    let p = Quaternion(v);

    (q * p * q‾).v
}
operator 0 + 1  = func int  (int a, int b) { builtin.add(a, b) }
operator 0 - 1  = func int  (int a, int b) { builtin.sub(a, b) }
operator 0 * 1  = func int  (int a, int b) { builtin.mul(a, b) }
operator 0 < 1  = func bool (int a, int b) { builtin.lt (a, b) }
operator 0 > 1  = func bool (int a, int b) { builtin.gt (a, b) }
operator 0 <= 1 = func bool (int a, int b) { builtin.lte(a, b) }
operator 0 >= 1 = func bool (int a, int b) { builtin.gte(a, b) }
operator 0 ^ 1  = func int  (int a, int b) { builtin.xor(a, b) }
operator 0 | 1  = func int  (int a, int b) { builtin.or (a, b) }
operator 0 & 1  = func int  (int a, int b) { builtin.and(a, b) }
operator 0 << 1 = func int  (int a, int b) { builtin.shl(a, b) }
operator 0 >> 1 = func int  (int a, int b) { builtin.shr(a, b) }
operator     -0 = func int  (int a)        { builtin.neg(a, b) }
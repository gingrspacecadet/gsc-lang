type Bool = int: == 0 || == 1;
Bool false = 0;
Bool true = 1;

operator 0 || 1 = func Bool (Bool a, Bool b) builtin.orl (a, b)
operator 0 && 1 = func Bool (Bool a, Bool b) builtin.andl(a, b)
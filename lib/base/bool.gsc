type bool = int: == 0 || == 1;
bool false = 0;
bool true = 1;

operator 0 || 1 = func bool (bool a, bool b) { builtin.orl (a, b) }
operator 0 && 1 = func bool (bool a, bool b) { builtin.andl(a, b) }
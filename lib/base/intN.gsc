let gen_int = func builtin.expr (bool signed, int N) {
    let name;
    if signed {
        name = f"int{N}";
        `{
            @public @alias type %name = int: >= -(2 ** (%N - 1)) && < (2 ** (%N - 1));
        }
    } else {
        name = f"uint{N}";
        `{
            @public @alias type %name = int: >= 0 && < (2 ** %N);
        }
    }
}

gen_int(false,  8);
gen_int(false, 16);
gen_int(false, 32);
gen_int(false, 64);
gen_int(true,   8);
gen_int(true,  16);
gen_int(true,  32);
gen_int(true,  64);
let gen_int = func builtin.expr (Bool signed, Int N) {
    let name;
    if signed {
        name = f"Int{N}";
        `{
            @public @alias type %name = Int: >= -(2 ** (%N - 1)) && < (2 ** (%N - 1));
        }
    } else {
        name = f"UInt{N}";
        `{
            @public @alias type %name = Int: >= 0 && < (2 ** %N);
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
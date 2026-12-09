#ifndef UNICODE_H
#define UNICODE_H

#include "common.h"

// Remember to run `make vendor` to get access to the unicode tables!

bool cp_is_xid_start(uint32 cp);
bool cp_is_xid_continue(uint32 cp);

bool cp_is_cat_p(uint32 cp);
bool cp_is_cat_s(uint32 cp);
bool cp_is_cat_zs(uint32 cp);
bool cp_is_cat_zl(uint32 cp);
bool cp_is_cat_zp(uint32 cp);

#endif
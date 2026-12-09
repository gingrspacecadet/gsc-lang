#include <string.h>
#include "unicode.h"
#include "dcp_table.h"
#include "dgc_table.h"

private DcpProperty find_dcp_prop(String name) {
    for (size_t i = 0; i < sizeof(dcp_properties) / sizeof(dcp_properties[0]); i++) {
        DcpProperty p = dcp_properties[i];
        if (str_eq(p.name, name))
            return p;
    }

    fprintf(stderr, "Unknown DCP property "STR_FMT "!\n", STR_ARG(name));
    assert(false);
}

private bool is_prop(uint32 cp, String name) {
    DcpProperty prop = find_dcp_prop(name);

    size_t low = 0;
    size_t high = prop.num_ranges;

    while (low < high) {
        size_t mid = low + (high - low) / 2;

        if (cp < prop.ranges[mid].start) {
            high = mid;
        } else if (cp > prop.ranges[mid].end) {
            low = mid + 1;
        } else {
            return true;
        }
    }

    return false;
}


private DgcCategory find_dgc_cat(String name) {
    for (size_t i = 0; i < sizeof(dgc_categories) / sizeof(dgc_categories[0]); i++) {
        DgcCategory c = dgc_categories[i];
        if (name.len != 2) break;

        if (c.name.ptr[0] == name.ptr[0]) {
            if (name.ptr[1] == '*' || c.name.ptr[1] == name.ptr[1])
                return c;
        }
    }

    fprintf(stderr, "Unknown DGC category "STR_FMT "!\n", STR_ARG(name));
    assert(false);
}

private bool is_cat(uint32 cp, String name) {
    DgcCategory cat = find_dgc_cat(name);

    size_t low = 0;
    size_t high = cat.num_ranges;

    while (low < high) {
        size_t mid = low + (high - low) / 2;

        if (cp < cat.ranges[mid].start) {
            high = mid;
        } else if (cp > cat.ranges[mid].end) {
            low = mid + 1;
        } else {
            return true;
        }
    }

    return false;
}

bool cp_is_xid_start(uint32 cp) {
    return is_prop(cp, DCP_PROP_XID_Start);
}

bool cp_is_xid_continue(uint32 cp) {
    return is_prop(cp, DCP_PROP_XID_Continue);
}

bool cp_is_cat_p(uint32 cp) {
    return is_cat(cp, S("P*"));
}

bool cp_is_cat_s(uint32 cp) {
    return is_cat(cp, S("S*"));
}

bool cp_is_cat_zs(uint32 cp) {
    return is_cat(cp, DGC_CAT_Zs);
}

bool cp_is_cat_zl(uint32 cp) {
    return is_cat(cp, DGC_CAT_Zl);
}

bool cp_is_cat_zp(uint32 cp) {
    return is_cat(cp, DGC_CAT_Zp);
}

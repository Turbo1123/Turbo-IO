#ifndef TURBO_10715_DASHBOARD_ABI_H
#define TURBO_10715_DASHBOARD_ABI_H

/* Offsets in the hash-pinned stock AP. The projection and query descriptor
 * both borrow the manager's live layout vector. */
enum {
    TDC107_SIMPLE = 0x14,
    TDC107_STYLE = 0x18,
    TDC107_NUMERIC_VECTOR = 0x1c,
    TDC107_MANAGER_VECTOR = 0x28,
    TDC107_CONTROLLER = 0x378,
    TDC107_QUERY_VECTOR = 0x0c,
    TDC107_PROJECTION_VECTOR = 8,
    TDC107_PROJECTION_REVISION = 12,
    TDC107_PROJECTION_BYTES = 0x15c,
    TDC107_NATIVE_LIMIT = 9,
};

#endif

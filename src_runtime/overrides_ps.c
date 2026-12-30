#include <stdint.h>
typedef void (*nfs_override_fn)(void);
nfs_override_fn nfs_override_lookup(uint32_t va) { (void)va; return 0; }
int nfs_override_count(void) { return 0; }

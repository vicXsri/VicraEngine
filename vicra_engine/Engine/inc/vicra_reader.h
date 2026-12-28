#ifndef VICRA_READER_H
#define VICRA_READER_H
#include "vicra_package.h"
/* Loads a package into the code cache. False if it is malformed or does not fit. */
bool vicra_catalog_read(const char *path,vicra_package_t *out);
#endif

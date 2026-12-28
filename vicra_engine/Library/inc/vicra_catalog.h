#ifndef VICRA_CATALOG_H
#define VICRA_CATALOG_H
#include "lvgl/lvgl.h"
#include "vicra_config.h"
#include "vicra_package.h"
#define VICRA_CATALOG_MAX (VICRA_EXTERNAL_RAM ? 24U : 4U)
/* Finds the games on the SD card. Indexes below are 0 to count-1. */
void vicra_catalog_scan(void);
unsigned vicra_catalog_count(void);
const vicra_package_t *vicra_catalog_package(unsigned index);
const lv_image_dsc_t *vicra_catalog_icon(unsigned index); /* NULL: use the placeholder. */
#endif

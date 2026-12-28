#ifndef VICRA_HOST_H
#define VICRA_HOST_H
#include "vicra_package.h"
bool vicra_launch(const vicra_package_t *pkg);
void vicra_step(void);
bool vicra_close(void);
bool vicra_game_active(void);
#endif

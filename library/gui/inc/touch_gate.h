#ifndef VICRA_TOUCH_GATE_H
#define VICRA_TOUCH_GATE_H
#include <stdint.h>
#include <stdbool.h>
typedef struct {uint16_t x,y,candidate_x,candidate_y;uint32_t candidate_at;bool pressed,candidate;} touch_gate_t;
static unsigned touch_distance(uint16_t a,uint16_t b){return a>b?a-b:b-a;}
static bool touch_gate_update(touch_gate_t *g,bool down,bool valid,uint16_t x,uint16_t y,uint32_t now)
{
 if(!down || !valid){g->pressed=false;g->candidate=false;return false;}
 bool jump=g->pressed && (touch_distance(x,g->x)>80U || touch_distance(y,g->y)>60U);
 if(g->pressed && !jump){g->x=x;g->y=y;g->candidate=false;return true;}
 if(!g->candidate || now-g->candidate_at>200U || touch_distance(x,g->candidate_x)>18U || touch_distance(y,g->candidate_y)>18U){
  g->candidate=true;g->candidate_x=x;g->candidate_y=y;g->candidate_at=now;return g->pressed;
 }
 if(now-g->candidate_at<15U)return g->pressed;
 g->x=x;g->y=y;g->pressed=true;g->candidate=false;return true;
}
#endif

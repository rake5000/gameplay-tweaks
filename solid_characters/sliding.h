#pragma once
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
static float character_radius=.25f;
static inline float valid_radius(float value) {return !isfinite(value)?.25f:fmaxf(.05f,fminf(.45f,value));}
static inline double body_distance(void) {return 2.0*valid_radius(character_radius);}
typedef struct {float x,y,z;} Position;
static double distance_xz(Position a,Position b) {return hypot((double)a.x-b.x,(double)a.z-b.z);}

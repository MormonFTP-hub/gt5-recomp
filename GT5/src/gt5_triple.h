// gt5_triple.h - three screens around the player (gt5_triple.cpp). Everything answers "no" while they aren't on.
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
int gt5_triple_on(void);
// A projection of the race camera, wide enough for the three screens from now on, and the renderer told. 0: not one for the whole picture, as
// it was. middle (or NULL): what the middle screen alone sees by, for what is drawn over it.
int gt5_triple_widen(float m[16], float middle[16]);
// 1: this thread widens the camera's projection itself, later (gt5_freecam.cpp, around the game's function).
void gt5_triple_later(int on);
#ifdef __cplusplus
}
#endif

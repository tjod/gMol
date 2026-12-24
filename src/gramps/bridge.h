#ifndef BRIDGE_H
#define BRIDGE_H

#ifdef __cplusplus

extern "C" {
#endif

// C-compatible function signature
void qtGLwindowSize(int *width, int *height);
// cpp function in qt gramps.cpp
void qtReadPixels(int x, int y, int width, int height, unsigned int type, unsigned int data_type, void* buffer);
#ifdef __cplusplus
}
#endif

#endif // BRIDGE_H

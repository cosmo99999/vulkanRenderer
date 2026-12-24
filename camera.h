#include <cglm/cglm.h>
#include <cglm/io.h>
#include <cglm/struct.h>
#include <cglm/struct/affine-pre.h>
#include <cglm/struct/affine.h>
#include <cglm/struct/cam.h>
#include <cglm/struct/clipspace/persp_rh_zo.h>
#include <cglm/struct/mat4.h>
#include <cglm/util.h>

typedef struct {
  vec3s pos;
  vec3s front;
  vec3s up;
  vec3s right;
  vec3s worldUp;
  float yaw;
  float pitch;
  float moveSpeed;
  float mouseSens;
} Camera;

typedef enum {
  KEYBOARD_W = (1 << 0),
  KEYBOARD_A = (1 << 1),
  KEYBOARD_S = (1 << 2),
  KEYBOARD_D = (1 << 3),
  KEYBOARD_SPACE = (1 << 4),
  KEYBOARD_C = (1 << 5),
} KEYBOARD_INPUT;

void camera_update(Camera* c);
void camera_keyboard_handler(Camera* c, uint32_t keyboardInput, float deltaTime);
void camera_mouse_handler(Camera* c, double xoffset, float yoffset);
Camera create_camera(vec3s pos);
mat4s camera_view_matrix(Camera*c);



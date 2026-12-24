#include "vulkanApp.h"
#include "sphere.h"

extern Vulkan_App* app;
extern AppGlobals globals;

typedef struct {
  float pos[3];
  float norm[3];
  float texCoord[2];
} SphereVertex;
typedef struct {
  mat4s view;
  mat4s model;
  mat4s proj;
  mat4s normalMatrix;
  f32 lightPos[4];
  f32 viewPos[4];
} SphereUBO;
void sphereUpdateUBO(Object* sphere){
  SphereUBO ubo = {0};
  static u32 rotation = 0.0f;
  rotation += globals.deltaTime * 300.0f;
  vec3s worldPos = (vec3s){{0.1f, 0.1f, 0.1f}};
  float aspectRatio = (float)app->swapChainExtent.width / (float)app->swapChainExtent.height;

  ubo.model = glms_mat4_identity();
  ubo.model = glms_translate_make(worldPos);
  ubo.model = glms_rotate(ubo.model, glm_rad(rotation), (vec3s){{0.0f, 1.0f, 0.0f}});
  ubo.model = glms_rotate(ubo.model, glm_rad(-90.0f), (vec3s){{1.0f, 0.0f, 0.0f}});
  ubo.view = camera_view_matrix(&globals.camera);
  ubo.proj = glms_perspective_rh_zo(glm_rad(45), aspectRatio, 0.01f, 200.0f);
  mat3s normalMatrix = glms_mat4_pick3(ubo.model);
  normalMatrix = glms_mat3_inv(normalMatrix);
  normalMatrix = glms_mat3_transpose(normalMatrix);
  ubo.normalMatrix = glms_mat4_ins3(normalMatrix, glms_mat4_identity());
  memcpy(ubo.lightPos, &globals.lightPos, 3 * sizeof(float));
  memcpy(ubo.viewPos, &globals.camera.pos, 3 * sizeof(float));

  memcpy(sphere->ubo.bufferMemoryMapped[app->frameIndex], &ubo, sizeof(ubo));
}
Object makeSphere(){
  Object sphere = {0};
  Array vertices = arr_create(sizeof(SphereVertex));
  Array indices = arr_create(sizeof(u32));
  sphere.uboUpdate = sphereUpdateUBO;
  sphere.instanceCount = 1;

  VkFormat formats[3] = {
    VK_FORMAT_R32G32B32_SFLOAT,
    VK_FORMAT_R32G32B32_SFLOAT,
    VK_FORMAT_R32G32_SFLOAT,
  };
  u32 offsets[3] = {
    offsetof(SphereVertex, pos),
    offsetof(SphereVertex, norm),
    offsetof(SphereVertex, texCoord),
  };
  buildSphere(
      &vertices,
      &indices,
      500,
      500,
      1.0f
  );
  
  char* filePaths[] = {
    "textures/rustedIron/basecolour.png",
    "textures/rustedIron/normal.png",
    "textures/rustedIron/metallic.png",
    "textures/rustedIron/roughness.png",
  };
  VkFormat imageFormats[] = {
    VK_FORMAT_R8G8B8A8_SRGB,
    VK_FORMAT_R8G8B8A8_UNORM,
    VK_FORMAT_R8G8B8A8_UNORM,
    VK_FORMAT_R8G8B8A8_UNORM
  };
  u32 textureCount = 4;
  sphere.textures = createTextures(filePaths, imageFormats,textureCount);
  sphere.vertexData = createVertexData(
      formats, 
      offsets, 
      3, 
      sizeof(SphereVertex), 
      &vertices, 
      &indices
  );
  sphere.ubo = createUBO(sizeof(SphereUBO));
  createPipeline(&sphere, "shaders/sphere.spv");
  return sphere;
}

#define MESH_W 100
#define MESH_H 100

typedef struct {
  f32 pos[3];
  f32 texCoord[2];
} MeshVertex;
typedef struct {
  mat4s view;
  mat4s model;
  mat4s proj;
  mat4s normalMatrix;
  f32 lightPos[4];
  f32 viewPos[4];
} MeshUBO;
typedef struct {
  f32 pos[4];
  f32 noise[MESH_H * MESH_W];
} MeshSSBO;
void meshUpdateUBO(Object* sphere){
  MeshUBO ubo = {0};
  static u32 rotation = 0.0f;
  rotation += globals.deltaTime * 300.0f;
  vec3s worldPos = (vec3s){{0.1f, 0.1f, 0.1f}};
  float aspectRatio = (float)app->swapChainExtent.width / (float)app->swapChainExtent.height;

  ubo.model = glms_mat4_identity();
  ubo.model = glms_translate_make(worldPos);
  ubo.model = glms_rotate(ubo.model, glm_rad(rotation), (vec3s){{0.0f, 1.0f, 0.0f}});
  ubo.model = glms_rotate(ubo.model, glm_rad(-90.0f), (vec3s){{1.0f, 0.0f, 0.0f}});
  ubo.view = camera_view_matrix(&globals.camera);
  ubo.proj = glms_perspective_rh_zo(glm_rad(45), aspectRatio, 0.01f, 200.0f);
  mat3s normalMatrix = glms_mat4_pick3(ubo.model);
  normalMatrix = glms_mat3_inv(normalMatrix);
  normalMatrix = glms_mat3_transpose(normalMatrix);
  ubo.normalMatrix = glms_mat4_ins3(normalMatrix, glms_mat4_identity());
  memcpy(ubo.lightPos, &globals.lightPos, 3 * sizeof(float));
  memcpy(ubo.viewPos, &globals.camera.pos, 3 * sizeof(float));

  memcpy(sphere->ubo.bufferMemoryMapped[app->frameIndex], &ubo, sizeof(ubo));
}
Object makeMesh(){
  Object mesh = {0};
  Array vertices = arr_create(sizeof(MeshVertex));
  Array indices = arr_create(sizeof(u32));
  mesh.uboUpdate = sphereUpdateUBO;
  mesh.instanceCount = 1;

  VkFormat formats[2] = {
    VK_FORMAT_R32G32B32_SFLOAT,
    VK_FORMAT_R32G32_SFLOAT,
  };
  u32 offsets[2] = {
    offsetof(MeshVertex, pos),
    offsetof(MeshVertex, texCoord),
  };
  
  u32 counter = 0;
  for(int i = 0; i < MESH_H; i++){
    for(int j = 0; j < MESH_W; j++){
      float y = i / (float)MESH_H;
      float x = i / (float)MESH_W;
      MeshVertex v;
      v.pos[0] = x;
      v.pos[1] = y;
      v.pos[2] = 0.0f;
      v.texCoord[0] = x;
      v.texCoord[1] = y;
      arr_push(&vertices, &v);
      arr_push(&indices, &counter);
      counter++;
    }
  }

  NoiseParams noiseParams = {
    .octaves = 8,
    .amplitude = 1.0f,
    .frequency = 1.0f,
    .gain = 0.5f,
    .xOffset = 0,
    .yOffset = 0,
  };
  Noise n = noise(100, 100, &noiseParams);
  MeshSSBO ssboData = {0};
  f32 pos[4] = {0};
  for(int i = 0; i < FRAMES_IN_FLIGHT; i++){
    memcpy(ssboData.pos, &pos, sizeof(pos));
    memcpy(ssboData.noise, &n.data, sizeof(MESH_H * MESH_H));
  }
  mesh.vertexData = createVertexData(
      formats, 
      offsets, 
      2, 
      sizeof(MeshVertex), 
      &vertices, 
      &indices
  );
  mesh.ssbo = createStorageBuffer(sizeof(MeshSSBO));
  mesh.ubo = createUBO(sizeof(MeshUBO));
  createPipeline(&mesh, "shaders/mesh.spv");
  return mesh;
}


void handleInputs(f32 deltaTime){
    u32 keyboardInput = 0;
    float lightSens = 5.0f;
    vec3s* lightPos = &globals.lightPos;
    if(glfwGetKey(app->window, GLFW_KEY_ESCAPE))
      glfwSetWindowShouldClose(app->window, 1);
    if(glfwGetKey(app->window, GLFW_KEY_LEFT_SHIFT)){
      if(glfwGetKey(app->window, GLFW_KEY_W))
        lightPos->x += deltaTime * lightSens;
      if(glfwGetKey(app->window, GLFW_KEY_S))
        lightPos->x -= deltaTime * lightSens;
      if(glfwGetKey(app->window, GLFW_KEY_A))
        lightPos->z += deltaTime * lightSens;
      if(glfwGetKey(app->window, GLFW_KEY_D))
        lightPos->z -= deltaTime * lightSens;
      if(glfwGetKey(app->window, GLFW_KEY_SPACE))
        lightPos->y += deltaTime * lightSens;
      if(glfwGetKey(app->window, GLFW_KEY_C))
        lightPos->y -= deltaTime * lightSens;
    }else{
      if(glfwGetKey(app->window, GLFW_KEY_W))
        keyboardInput |= KEYBOARD_W;
      if(glfwGetKey(app->window, GLFW_KEY_S))
        keyboardInput |= KEYBOARD_S;
      if(glfwGetKey(app->window, GLFW_KEY_A))
        keyboardInput |= KEYBOARD_A;
      if(glfwGetKey(app->window, GLFW_KEY_D))
        keyboardInput |= KEYBOARD_D;
      if(glfwGetKey(app->window, GLFW_KEY_SPACE))
        keyboardInput |= KEYBOARD_SPACE;
      if(glfwGetKey(app->window, GLFW_KEY_C))
        keyboardInput |= KEYBOARD_C;
    }

    camera_keyboard_handler(&globals.camera, keyboardInput, deltaTime);
}


void mainLoop(){
  while(!glfwWindowShouldClose(app->window)){
    glfwPollEvents();
    static float lastTime = 0.0f;
    if(lastTime == 0.0f)
      lastTime = glfwGetTime();
    else{
      globals.deltaTime = glfwGetTime() - lastTime;
      lastTime = glfwGetTime();
    }
    handleInputs(globals.deltaTime);
    drawFrame();
  }
}

int main(){
  Camera cam = create_camera((vec3s){{0.0f, 0.0f, 0.0f}});
  vec3s lightPos = (vec3s){{2.0f, 2.0f, 0.0f}};
  vec3s clearColour = (vec3s){{0.1f, 0.0f, 0.0f}};
  // initGlobals(cam, clearColour, lightPos);
  // initVulkan();
  // Object sphere = makeSphere();
  // arr_push(&app->objects, &sphere);
  Object mesh = makeMesh();
  arr_push(&app->objects, &mesh);
  mainLoop();
}

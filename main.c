#include "vulkanApp.h"
#include "sphere.h"
#include "includes/uthash.h"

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

#define MESH_FIDELITY 250
#define CHUNK_W 5
#define CHUNK_H 5
#define CHUNK_LOAD_DIST 6

typedef struct {
  f32 pos[3];
  u32 texCoord[2];
} MeshVertex;
typedef struct {
  mat4s view;
  mat4s proj;
  f32 lightPos[4];
  f32 viewPos[4];
  f32 chunkHeightModifier;
} MeshUBO;
typedef struct {
  f32 pos[4];
  mat4s model;
  f32 noise[MESH_FIDELITY * MESH_FIDELITY];
} MeshSSBO;
void meshUpdateUBO(Object* mesh){
  MeshUBO ubo = {0};
  vec3s worldPos = (vec3s){{0.1f, 0.1f, 0.1f}};
  float aspectRatio = (float)app->swapChainExtent.width / (float)app->swapChainExtent.height;

  ubo.chunkHeightModifier = (float)CHUNK_W * 0.5f;
  ubo.view = camera_view_matrix(&globals.camera);
  ubo.proj = glms_perspective_rh_zo(glm_rad(45), aspectRatio, 0.01f, 200.0f);
  memcpy(ubo.lightPos, &globals.lightPos, 3 * sizeof(float));
  memcpy(ubo.viewPos, &globals.camera.pos, 3 * sizeof(float));
  memcpy(mesh->ubo.bufferMemoryMapped[app->frameIndex], &ubo, sizeof(ubo));
}
Object makeMesh(){
  Object mesh = {0};
  Array vertices = arr_create(sizeof(MeshVertex));
  Array indices = arr_create(sizeof(u32));
  mesh.uboUpdate = meshUpdateUBO;
  mesh.instanceCount = CHUNK_LOAD_DIST * CHUNK_LOAD_DIST;

  VkFormat formats[2] = {
    VK_FORMAT_R32G32B32_SFLOAT,
    VK_FORMAT_R32G32_UINT,
  };
  u32 offsets[2] = {
    offsetof(MeshVertex, pos),
    offsetof(MeshVertex, texCoord),
  };
  
  for(int i = 0; i < MESH_FIDELITY; i++){
    for(int j = 0; j < MESH_FIDELITY; j++){
      float y = i / ((float)MESH_FIDELITY - 1);
      float x = j / ((float)MESH_FIDELITY - 1);
      MeshVertex v;
      v.pos[0] = x * CHUNK_W;
      v.pos[1] = 0.0f;
      v.pos[2] = y * CHUNK_H;
      v.texCoord[0] = i;
      v.texCoord[1] = j;
      arr_push(&vertices, &v);
    }
  }

  for(int i = 0; i < MESH_FIDELITY - 1; i++){
    for(int j = 0; j < MESH_FIDELITY - 1; j++){
      u32 topleft = i * MESH_FIDELITY + j;
      u32 topright = i * MESH_FIDELITY + j + 1;
      u32 bottomleft = (i + 1) * MESH_FIDELITY + j;
      u32 bottomright = (i + 1) * MESH_FIDELITY + j + 1;
      arr_push(&indices, &topleft);
      arr_push(&indices, &topright);
      arr_push(&indices, &bottomleft);

      arr_push(&indices, &topright);
      arr_push(&indices, &bottomleft);
      arr_push(&indices, &bottomright);
    }
  }


  mesh.ssbo = createStorageBuffer(sizeof(MeshSSBO) * mesh.instanceCount);
  mesh.vertexData = createVertexData(
      formats, 
      offsets, 
      2, 
      sizeof(MeshVertex), 
      &vertices, 
      &indices
  );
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

typedef struct {
  vec3s origin;
  f32 noise[MESH_FIDELITY * MESH_FIDELITY * sizeof(f32)];
  UT_hash_handle hh;
} Chunk;
Chunk* chunks = NULL;
void *meshSSBO[FRAMES_IN_FLIGHT];
float floorOfMultiple(float value, float multiple){
  return floor(value / multiple) * multiple;
}
float closestMultiple(float value, float multiple){
  return round(value / multiple) * multiple;
}
void createChunk(vec3s originPos){
  Chunk* result = malloc(sizeof(Chunk));
  NoiseParams noiseParams = {
    .octaves = 8,
    .amplitude = 0.5f,
    .frequency = 1.0f / MESH_FIDELITY * 1.5f,
    .gain = 0.5f,
    .xOffset = 0.001 + originPos.x / (float)CHUNK_W * (MESH_FIDELITY - 1),
    .yOffset = 0.001 + originPos.z / (float)CHUNK_H * (MESH_FIDELITY - 1),
  };

  printf("created chunk at\n");
  printvec3s(originPos);
  Noise_f n = noisef(MESH_FIDELITY, MESH_FIDELITY, &noiseParams);
  memcpy(result->noise, n.data, MESH_FIDELITY * MESH_FIDELITY * 4);
  result->origin = originPos;
  HASH_ADD(hh, chunks, origin, sizeof(vec3s), result);
}

void mapUpdate(){
  vec3s playerPos = globals.camera.pos;
  Chunk* centreChunk = NULL;

  vec3s originOfCurrentChunk = {
    .x = closestMultiple(playerPos.x + 0.0f, CHUNK_W),
    .z = closestMultiple(playerPos.z + 0.0f, CHUNK_H),
    .y = +0.0f
  };

  HASH_FIND(hh, chunks, &originOfCurrentChunk, sizeof(vec3s), centreChunk);
  if(!centreChunk){
    createChunk(originOfCurrentChunk);
    HASH_FIND(hh, chunks, &originOfCurrentChunk, sizeof(vec3s), centreChunk);
  }

  u32 size = sizeof(MeshSSBO) * CHUNK_LOAD_DIST * CHUNK_LOAD_DIST;
  MeshSSBO *ssboData = malloc(size);
  i32 distance = CHUNK_LOAD_DIST / 2;
  u32 counter = 0;
  for(int i = -distance; i < distance; i++){
    for(int j = -distance; j < distance; j++){
      Chunk* thisChunk = NULL;
      vec3s originOfThisChunk = {
        .x = originOfCurrentChunk.x + i * CHUNK_W,
        .z = originOfCurrentChunk.z + j * CHUNK_H,
        .y = 0.0f
      };
      HASH_FIND(hh, chunks, &originOfThisChunk, sizeof(vec3s), thisChunk);
      if(!thisChunk){
        createChunk(originOfThisChunk);
        HASH_FIND(hh, chunks, &originOfThisChunk, sizeof(vec3s), thisChunk);
      }

      vec3s chunkCentre = {
        .x = thisChunk->origin.x + CHUNK_W / 2.0f,
        .z = thisChunk->origin.z + CHUNK_H / 2.0f,
        .y = 0.0f
      };
      ssboData[counter].model = glms_mat4_identity();
      ssboData[counter].model = glms_translate_make(chunkCentre);
      memcpy(ssboData[counter].pos, &chunkCentre, sizeof(vec3s));
      memcpy(ssboData[counter].noise, thisChunk->noise, MESH_FIDELITY * MESH_FIDELITY * 4);
      counter++;
    }
  }

  memcpy(meshSSBO[app->frameIndex], ssboData, sizeof(MeshSSBO) * CHUNK_LOAD_DIST * CHUNK_LOAD_DIST);
  free(ssboData);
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
    mapUpdate();
    drawFrame();
  }
}

int main(){
  Camera cam = create_camera((vec3s){{0.0f, 0.0f, 0.0f}});
  vec3s lightPos = (vec3s){{2.0f, 2.0f, 0.0f}};
  vec3s clearColour = (vec3s){{0.1f, 0.0f, 0.0f}};
  initGlobals(cam, clearColour, lightPos);
  initVulkan();
  Object mesh = makeMesh();
  arr_push(&app->objects, &mesh);
  meshSSBO[0] = mesh.ssbo.storageMemoryMapped[0];
  meshSSBO[1] = mesh.ssbo.storageMemoryMapped[1];
  mainLoop();
}

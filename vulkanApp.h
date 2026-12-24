#include <assert.h>
#include <inttypes.h>
#include <stb_image.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <vulkan/vulkan_core.h>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <uthash.h>
#include "perlin/perlin.h"
#include "camera.h"
#include <roz_array.h>
#include <tinyobj_loader_c.h>

#define FRAMES_IN_FLIGHT 2

void printvec3s(vec3s vec);
typedef struct {
  VkImage textureImage;
  VkDeviceMemory imageMemory;
  VkImageView imageView;
  VkSampler sampler;
} Texture;

typedef struct {
  VkVertexInputBindingDescription bindingDescription;
  VkVertexInputAttributeDescription attribs[10];
  u32 atrribDescriptionCount;
  VkBuffer vertexBuffer;
  VkDeviceMemory vertexBufferMemory;
  VkBuffer indexBuffer;
  VkDeviceMemory indexBufferMemory;
  Array vertices;
  Array indices;
} VertexData;

typedef struct {
  VkBuffer buffer[FRAMES_IN_FLIGHT];
  VkDeviceMemory bufferMemory[FRAMES_IN_FLIGHT];
  void *bufferMemoryMapped[FRAMES_IN_FLIGHT];
  u32 size;
} UBO;

typedef struct {
  VkBuffer buffer[FRAMES_IN_FLIGHT];
  VkDeviceMemory bufferMemory[FRAMES_IN_FLIGHT];
  void *storageMemoryMapped[FRAMES_IN_FLIGHT];
  u32 size;
} SSBO;

typedef struct {
  VkDescriptorSetLayout descriptorSetLayout;
  VkDescriptorPool descriptorPool;
  VkDescriptorSet descriptorSets[FRAMES_IN_FLIGHT];
  VkPipelineLayout layout;
  VkPipeline pipeline;
} Pipeline;

typedef struct Object Object;

struct Object {
  VertexData vertexData;
  Pipeline pipeline;
  Array textures;
  UBO ubo;
  SSBO ssbo;

  void (*uboUpdate)(Object* o);

  u32 instanceCount;
  Array instanceData;
};

VertexData createVertexData(VkFormat* formats, u32* offsets, u32 count, u32 totalSize, Array *vertices, Array *indices);
Array createTextures(char** filePaths, VkFormat* formats, u32 count);
UBO createUBO(u32 size);
void createPipeline(Object* o, char* shaderPath);


typedef struct {
  GLFWwindow *window;
  VkInstance instance;
  VkPhysicalDevice physicalDevice;
  VkDevice device;
  VkQueue graphicsQueue;
  VkQueue presentQueue;
  VkSurfaceKHR surface;
  VkSwapchainKHR swapChain;
  VkImage *swapChainImages;
  uint32_t swapChainImageCount;
  VkSurfaceFormatKHR swapChainSurfaceFormat;
  VkExtent2D swapChainExtent;
  VkImageView *swapChainImageViews;
  uint32_t swapChainImageViewCount;
  VkCommandPool commandPool;
  VkCommandBuffer *commandBuffers;
  uint32_t queueIndex;
  VkSemaphore *presentCompleteSemaphore;
  VkSemaphore *renderFinishedSemaphore;
  VkFence *inFlightFences;
  uint32_t frameIndex;
  bool framebufferResized;
  VkImage depthImage;
  VkDeviceMemory depthImageMemory;
  VkImageView depthImageView;
  Array objects;
} Vulkan_App;

typedef struct {
  vec3s clearColour;
  vec3s lightPos;
  Camera camera;
  float deltaTime;
  float totalTime;
} AppGlobals;

void initGlobals(Camera c, vec3s clearColour, vec3s lightPos);
void initWindow(
    u32 w, u32 h,void(*mouse_callback)(GLFWwindow* window, double x, double y));
void createSurface();
void createInstance();
void pickPhysicalDevice();
void createLogicalDevice();
void createSwapChain();
void createImageViews();
void createGraphicsPipeline(Object* obj, char* shaderPath); 
void createCommandPool(); 
void createCommandBuffers();
void copyBuffer(VkBuffer src, VkBuffer dst, VkDeviceSize size);
SSBO createStorageBuffer(u32 allocSize);
void createVertexBuffer(VkBuffer* buffer, VkDeviceMemory *bufferMemory, Array *vertices);
void createIndexBuffer(VkBuffer* buffer, VkDeviceMemory *bufferMemory, Array *indices);
void createTextureImage(VkImage* image, VkDeviceMemory* imageMemory, char* image_path, VkFormat format);
void createTextureImageView(VkImageView* imageView, VkImage* image, VkFormat format);
void createTextureSampler(VkSampler* textureSampler);
void createDepthResources();
void createUniformBuffers(VkBuffer* buffers, VkDeviceMemory *bufferMemory, void** memoryMapped, u32 size);
void createDescriptorSetLayout(Object* obj);
void createDescriptorPools(Object* obj);
void createDescriptorSets(Object* obj);
void createSyncObjects();
void cleanupSwapchain();
void recreateSwapchain();
void recordCommandBuffer(uint32_t imageIndex);
void updateUniformBuffer(uint32_t currentImage);
void drawFrame();
void initVulkan();
void cleanup();

#include "vulkanApp.h"
#define ROZ_ARRAY_IMPLEMENTATION
#include "includes/roz_array.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#ifdef NDEBUG
const bool enableValidationLayers = false;
#else
const bool enableValidationLayers = true;
#endif


const char *validationLayers[] = {"VK_LAYER_KHRONOS_validation"};
const uint32_t vLayersCount = 1;

const char *requiredDeviceExtension[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
const uint32_t deviceExtensionCount = 1;

typedef struct {
  VkBuffer buffer;
  VkDeviceMemory memory;
} BufferPlusMemory;
typedef struct {
  VkImage image;
  VkDeviceMemory memory;
} ImagePlusMemory;

typedef struct {
  uint32_t graphicsFamily;
  uint32_t presentFamily;
  bool isSetGraphicsFamily;
  bool isSetPresentFamily;
} QueueFamilyIndices;

void printvec3s(vec3s vec){
  printf("x: %f y: %f z: %f\n", vec.x, vec.y, vec.z);
}
void throw(char *msg) {
  printf("%s\n", msg);
  exit(1);
}
char *readFile(const char *filename, size_t *outSize) {
  FILE *file = fopen(filename, "rb"); // "b" = binary, same role as std::ios::binary
  if (file == NULL) {
    throw("failed to open file!\n");
  }

  // seek to end to get size (same trick as ate + tellg)
  if (fseek(file, 0, SEEK_END) != 0) {
    fclose(file);
    throw("failed to seek file!\n");
  }

  long fileSize = ftell(file);
  if (fileSize < 0) {
    fclose(file);
    throw("failed to get file size!\n");
  }

  char *buffer = malloc((size_t)fileSize);
  if (buffer == NULL) {
    fclose(file);
    throw("failed to allocate file buffer!\n");
  }

  // seek back to beginning
  fseek(file, 0, SEEK_SET);

  size_t bytesRead = fread(buffer, 1, (size_t)fileSize, file);
  if (bytesRead != (size_t)fileSize) {
    free(buffer);
    fclose(file);
    throw("failed to read entire file!\n");
  }

  fclose(file);

  *outSize = (size_t)fileSize;
  return buffer;
}
bool checkValidationLayerSupport() {
  uint32_t layerCount;
  vkEnumerateInstanceLayerProperties(&layerCount, NULL);

  VkLayerProperties *avaliableLayers = malloc(sizeof(VkLayerProperties) * layerCount);
  VkResult result = vkEnumerateInstanceLayerProperties(&layerCount, avaliableLayers);
  if (result != VK_SUCCESS) {
    throw("failed to get validation layers from enumerate instance layer properties\n");
  }

  for (int i = 0; i < vLayersCount; i++) {
    const char *layerName = validationLayers[i];
    bool layerFound = false;

    for (int j = 0; j < layerCount; j++) {
      const char *layerPropName = avaliableLayers[j].layerName;
      printf("%s, %s\n", layerName, layerPropName);
      if (strcmp(layerName, layerPropName) == 0) {
        layerFound = true;
        break;
      }
    }
    if (!layerFound) {
      return false;
    }
  }
  free(avaliableLayers);
  return true;
}
void read_file_callback(void*ctx, const char* filename, int is_mtl, const char* obj_filename, char** buf, size_t* len){
    (void)ctx;
    (void)is_mtl;
    (void)obj_filename;
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        *buf = NULL;
        *len = 0;
        return;
    }
    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (file_size <= 0) {
        fclose(fp);
        *buf = NULL;
        *len = 0;
        return;
    }
    *buf = (char *)malloc((size_t)file_size + 1);
    *len = fread(*buf, 1, (size_t)file_size, fp);
    (*buf)[*len] = '\0';
    fclose(fp);
}

Vulkan_App* app;
AppGlobals globals;


void mouse_callback(GLFWwindow* window, double x, double y){
  static bool init = false;
  static float lastX = 0.0f;
  static float lastY = 0.0f;
  if(!init){
    init = true;
    lastX = (float)x;
    lastY = (float)y;
  }
  float xPos = (float)x - lastX;
  float yPos = (float)y - lastY;
  // printf("x %f\n", x);
  // printf("y %f\n", y);
  // printf("lastx %f\n", lastX);
  // printf("lasty %f\n", lastY);
  // printf("thisx %f\n", xPos);
  // printf("thisy %f\n", yPos);
  lastX = (float)x;
  lastY = (float)y;
  camera_mouse_handler(&globals.camera, xPos, yPos);
}
VkExtent2D chooseSwapExtent(VkSurfaceCapabilitiesKHR capabilities) {
  if (capabilities.currentExtent.width != UINT32_MAX) {
    return capabilities.currentExtent;
  }
  int width, height;
  glfwGetFramebufferSize(app->window, &width, &height);
  if (width > capabilities.maxImageExtent.width) {
    width = capabilities.maxImageExtent.width;
  }
  if (width < capabilities.minImageExtent.width) {
    width = capabilities.minImageExtent.width;
  }
  if (height > capabilities.maxImageExtent.height) {
    height = capabilities.maxImageExtent.height;
  }
  if (width < capabilities.minImageExtent.height) {
    width = capabilities.minImageExtent.height;
  }
  VkExtent2D result;
  result.height = height;
  result.width = width;
  return result;
}
uint32_t chooseSwapMinImageCount(VkSurfaceCapabilitiesKHR capabilities) {
  uint32_t minImageCount = 3u > capabilities.minImageCount ? 3u : capabilities.minImageCount;
  if ((0 < capabilities.maxImageCount) && (capabilities.maxImageCount < minImageCount)) {
    minImageCount = capabilities.maxImageCount;
  }
  return minImageCount;
}
VkSurfaceFormatKHR chooseSwapSurfaceFormat(VkSurfaceFormatKHR *avaliableFormats, int count) {
  VkSurfaceFormatKHR result = avaliableFormats[0];

  for (int i = 0; i < count; i++) {
    VkSurfaceFormatKHR format = avaliableFormats[i];
    if (format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR && format.format == VK_FORMAT_B8G8R8A8_SRGB) {
      result = format;
      break;
    }
  }
  return result;
}
VkPresentModeKHR chooseSwapPresentMode(VkPresentModeKHR *avaliablePresentModes, int count) {
  VkPresentModeKHR result = VK_PRESENT_MODE_FIFO_KHR;
  for (int i = 0; i < count; i++) {
    VkPresentModeKHR presentMode = avaliablePresentModes[i];
    if (presentMode == VK_PRESENT_MODE_FIFO_KHR) {
      result = presentMode;
    }
  }
  return result;
}
VkShaderModule createShaderModule(const char *code, size_t size) {
  VkShaderModuleCreateInfo shaderCreateInfo = {0};
  shaderCreateInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
  shaderCreateInfo.codeSize = size;
  shaderCreateInfo.pCode = (uint32_t *)code;
  VkShaderModule result;
  vkCreateShaderModule(app->device, &shaderCreateInfo, NULL, &result);
  return result;
}
void transition_image_layout(VkImage image, VkImageLayout old_layout, VkImageLayout new_layout,
                             VkAccessFlags2 src_access_mask, VkAccessFlags2 dst_access_mask,
                             VkPipelineStageFlags2 src_stage_mask, VkPipelineStageFlags2 dst_stage_mask,
                             VkImageAspectFlags image_aspect_flags

) {
  VkImageMemoryBarrier2 barrier = {0};
  barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
  barrier.srcStageMask = src_stage_mask;
  barrier.srcAccessMask = src_access_mask;
  barrier.dstStageMask = dst_stage_mask;
  barrier.dstAccessMask = dst_access_mask;
  barrier.oldLayout = old_layout;
  barrier.newLayout = new_layout;
  barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.image = image;
  barrier.subresourceRange = (VkImageSubresourceRange){.aspectMask = image_aspect_flags,
                                                       .baseMipLevel = 0,
                                                       .levelCount = 1,
                                                       .baseArrayLayer = 0,
                                                       .layerCount = 1};
  VkDependencyFlags d_flags = {0};

  VkDependencyInfo dependency_info = (VkDependencyInfo){
      .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
      .dependencyFlags = d_flags,
      .imageMemoryBarrierCount = 1,
      .pImageMemoryBarriers = &barrier,
  };
  vkCmdPipelineBarrier2(app->commandBuffers[app->frameIndex], &dependency_info);
}
uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) {
  VkPhysicalDeviceMemoryProperties memProperties = {0};
  vkGetPhysicalDeviceMemoryProperties(app->physicalDevice, &memProperties);
  for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
    if (typeFilter & (1 << i) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
      return i;
    }
  }
  throw("unable to find suitable device memory\n");
  return 0;
}
QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device) {
  QueueFamilyIndices indices = {.isSetGraphicsFamily = false};

  VkBool32 presentSupport = false;

  uint32_t queueFamilyCount = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, NULL);
  VkQueueFamilyProperties *queueFamilies = malloc(sizeof(VkQueueFamilyProperties) * queueFamilyCount);
  vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies);

  for (uint32_t i = 0; i < queueFamilyCount; i++) {
    VkQueueFamilyProperties queueFamiliy = queueFamilies[i];
    vkGetPhysicalDeviceSurfaceSupportKHR(device, i, app->surface, &presentSupport);
    if (queueFamiliy.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
      indices.graphicsFamily = i;
      indices.isSetGraphicsFamily = true;
    }
    if (presentSupport) {
      indices.presentFamily = i;
      indices.isSetPresentFamily = true;
      app->queueIndex = i;
    }
  }

  free(queueFamilies);
  return indices;
}
int rateDeviceSuitabilty(VkPhysicalDevice device) {
  int score = 0;
  VkPhysicalDeviceProperties properties;
  vkGetPhysicalDeviceProperties(device, &properties);

  if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
    score += 100;
  }

  QueueFamilyIndices indices = findQueueFamilies(device);
  if (!indices.isSetGraphicsFamily || !indices.isSetPresentFamily) {
    return -1;
  }
  return score;
}
static void framebufferResizeCallback(GLFWwindow *window, int width, int height) { 
  app->framebufferResized = true; 
}
BufferPlusMemory createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties) {
  VkBufferCreateInfo bufferInfo = {0};
  bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  bufferInfo.size = size;
  bufferInfo.usage = usage;

  VkBuffer buffer;
  vkCreateBuffer(app->device, &bufferInfo, VK_NULL_HANDLE, &buffer);

  VkMemoryRequirements memRequirements;
  vkGetBufferMemoryRequirements(app->device, buffer, &memRequirements);

  VkMemoryAllocateInfo allocInfo = {0};
  allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  allocInfo.allocationSize = memRequirements.size;
  allocInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties);

  VkDeviceMemory deviceMemory;
  vkAllocateMemory(app->device, &allocInfo, VK_NULL_HANDLE, &deviceMemory);

  vkBindBufferMemory(app->device, buffer, deviceMemory, 0);

  BufferPlusMemory result;
  result.buffer = buffer;
  result.memory = deviceMemory;
  return result;
}
ImagePlusMemory createImage(uint32_t width, uint32_t height, VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage, VkMemoryPropertyFlags properties){

  VkImageCreateInfo imageInfo = {0};
  imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  imageInfo.imageType = VK_IMAGE_TYPE_2D;
  imageInfo.format = format;
  imageInfo.extent = (VkExtent3D){width, height, 1};
  imageInfo.mipLevels = 1;
  imageInfo. arrayLayers = 1;
  imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
  imageInfo.usage = usage;
  imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  
  VkImage image = {0};
  vkCreateImage(app->device, &imageInfo, VK_NULL_HANDLE, &image);
  
  VkMemoryRequirements memRequirements = {0};
  vkGetImageMemoryRequirements(app->device, image, &memRequirements);

  VkMemoryAllocateInfo allocInfo = {0};
  allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  allocInfo.allocationSize = memRequirements.size;
  allocInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties);

  VkDeviceMemory imageMemory = {0};
  vkAllocateMemory(app->device, &allocInfo, VK_NULL_HANDLE, &imageMemory);

  vkBindImageMemory(app->device, image, imageMemory, 0);

  ImagePlusMemory result;
  result.image = image;
  result.memory = imageMemory;
  return result;
}
VkFormat findSupportedFormat(VkFormat *candidates, uint32_t candidateCount, VkImageTiling tiling, VkFormatFeatureFlags features) { 
  for (uint32_t i = 0; i < candidateCount; i++) { 
    VkFormatProperties props = {0}; 
    vkGetPhysicalDeviceFormatProperties(app->physicalDevice, candidates[i], &props); 
    if (
    ((tiling == VK_IMAGE_TILING_LINEAR) && 
     (props.linearTilingFeatures & features)) || 
    ((tiling == VK_IMAGE_TILING_OPTIMAL) && 
    (props.optimalTilingFeatures & features))) { 
      return candidates[i]; 
    }
  } throw("unable to find supported format"); 
  return candidates[0]; 
}
VkFormat findDepthFormat() {
  VkFormat candidates[3] = {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT};
  return findSupportedFormat(candidates, 3, VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
}
VkCommandBuffer beginSingleTimeCommands(){
  VkCommandBufferAllocateInfo allocInfo = {0};
  allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  allocInfo.commandPool = app->commandPool;
  allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  allocInfo.commandBufferCount = 1;

  VkCommandBuffer result = {0};
  vkAllocateCommandBuffers(app->device, &allocInfo, &result);

  VkCommandBufferBeginInfo beginInfo = {0};
  beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

  vkBeginCommandBuffer(result, &beginInfo);
  return result;
}
void endSingleTimeCommands(VkCommandBuffer *commandBuffer){
  vkEndCommandBuffer(*commandBuffer);
  
  VkSubmitInfo submitInfo = {0};
  submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers = commandBuffer;

  vkQueueSubmit(app->graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
  vkQueueWaitIdle(app->graphicsQueue);
  vkFreeCommandBuffers(app->device, app->commandPool, 1, commandBuffer);
}
void transitionImageLayout(VkCommandBuffer *commandBuffer, VkImage* image, VkImageLayout oldLayout, VkImageLayout newLayout){
  VkImageMemoryBarrier barrier = {
    .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
    .oldLayout = oldLayout,
    .newLayout = newLayout,
    .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
    .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
    .image = *image,
    .subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1}
  };
  VkPipelineStageFlags sourceStage;
  VkPipelineStageFlags destinationStage;

  if(oldLayout == VK_IMAGE_LAYOUT_UNDEFINED && newLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL){
    barrier.srcAccessMask = (VkAccessFlags){};
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;

    sourceStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    destinationStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
  }
  else if (oldLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL){
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

    sourceStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    destinationStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
  }
  else{
    throw("unsupported layout transition");
  }

  vkCmdPipelineBarrier(
      *commandBuffer,
      sourceStage, destinationStage, 
      0,
      0, NULL,
      0, NULL,
      1, &barrier
      );

}
void copyBufferToImage(VkCommandBuffer* commandBuffer, VkBuffer* buffer, VkImage* image, uint32_t width, uint32_t height){
  VkBufferImageCopy region = {
    .bufferOffset = 0,
    .bufferRowLength = 0,
    .bufferImageHeight = 0,
    .imageSubresource = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .mipLevel = 0, .baseArrayLayer = 0, .layerCount = 1},
    .imageOffset = {0, 0, 0},
    .imageExtent = {width, height, 1},
  };
  vkCmdCopyBufferToImage(*commandBuffer, *buffer, *image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
}
VkImageView createImageView(VkImage* image, VkFormat format, VkImageAspectFlags aspectFlags){
  VkImageViewCreateInfo imageViewCreateInfo = {
    .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
    .viewType = VK_IMAGE_VIEW_TYPE_2D,
    .format = format,
    .subresourceRange = (VkImageSubresourceRange){.aspectMask = aspectFlags, .levelCount = 1, .layerCount = 1},
    .image = *image,
  };
  VkImageView result;
  vkCreateImageView(app->device, &imageViewCreateInfo, NULL, &result);
  return result;
}

VertexData createVertexData(
    VkFormat* formats, 
    u32* offsets, 
    u32 count, 
    u32 totalSize,
    Array *vertices,
    Array *indices
){
  VertexData result;
  result.bindingDescription.binding = 0;
  result.bindingDescription.stride = totalSize;
  result.bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

  result.atrribDescriptionCount = count;
  for(int i = 0; i < count; i++){
    result.attribs[i].binding = 0;
    result.attribs[i].location = i;
    result.attribs[i].format = formats[i];
    result.attribs[i].offset = offsets[i];
  }
  createVertexBuffer(&result.vertexBuffer, &result.vertexBufferMemory, vertices);
  createIndexBuffer(&result.indexBuffer, &result.indexBufferMemory, indices);
  result.vertices = *vertices;
  result.indices = *indices;
  return result;
}
Array createTextures(char** filepaths, VkFormat* formats, u32 count){
  Array result = arr_create(sizeof(Texture));
  for(int i = 0; i < count; i++){
    Texture t = {0};
    createTextureImage(&t.textureImage, &t.imageMemory, filepaths[i], formats[i]);
    createTextureImageView(&t.imageView, &t.textureImage, formats[i]);
    createTextureSampler(&t.sampler);
    printf("loaded %s \n", filepaths[i]);
    arr_push(&result, &t);
  }
  return result;
}
UBO createUBO(u32 size){
  UBO result = {0};
  result.size = size;
  createUniformBuffers(result.buffer, result.bufferMemory, result.bufferMemoryMapped, size);
  return result;
}
void createPipeline(Object *o, char* shaderPath){
  createDescriptorSetLayout(o);
  createDescriptorPools(o);
  createDescriptorSets(o);
  createGraphicsPipeline(o, shaderPath);
  assert(o->pipeline.pipeline != VK_NULL_HANDLE);
}

void initGlobals(Camera c, vec3s clearColour, vec3s lightPos){
  globals.clearColour = clearColour;
  globals.camera = c;
  globals.lightPos = lightPos;
  globals.deltaTime = 0.0f;
  globals.totalTime = 0.0f;
}
void initWindow(u32 width, u32 height, void(*mc)(GLFWwindow* window, double x, double y) ){
  glfwInit();
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
  app->window = glfwCreateWindow(width, height, "VulkanApp", NULL, NULL);
  glfwSetFramebufferSizeCallback(app->window, framebufferResizeCallback);
  glfwSetCursorPosCallback(app->window, mc);
  glfwSetInputMode(app->window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}
void createSurface() {
  if (glfwCreateWindowSurface(app->instance, app->window, NULL, &app->surface) != VK_SUCCESS) {
    throw("failed to create surface\n");
  }
}
void createInstance() {
  if (enableValidationLayers && !checkValidationLayerSupport()) {
    throw("validation layers not avaliable\n");
  }
  VkApplicationInfo appInfo = {0};
  appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  appInfo.pApplicationName = "Hello triangle";
  appInfo.applicationVersion = VK_MAKE_VERSION(1, 3, 0);
  appInfo.engineVersion = VK_MAKE_VERSION(1, 3, 0);
  appInfo.pEngineName = "No engine";
  appInfo.apiVersion = VK_API_VERSION_1_4;

  VkInstanceCreateInfo createInfo = {0};
  createInfo.pApplicationInfo = &appInfo;
  createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;

  uint32_t glfwExtensionCount = 0;
  const char **glfwExtensions;
  glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

  createInfo.enabledExtensionCount = glfwExtensionCount;
  createInfo.ppEnabledExtensionNames = glfwExtensions;

  uint32_t extensionCount = 0;
  vkEnumerateInstanceExtensionProperties(NULL, &extensionCount, NULL);

  VkExtensionProperties *extensions = malloc(sizeof(VkExtensionProperties) * extensionCount);
  vkEnumerateInstanceExtensionProperties(NULL, &extensionCount, extensions);

  for (uint32_t i = 0; i < extensionCount; i++) {
    printf("%s\n", extensions[i].extensionName);
  }

  if (enableValidationLayers) {
    createInfo.enabledLayerCount = vLayersCount;
    createInfo.ppEnabledLayerNames = validationLayers;
  } else {
    createInfo.enabledLayerCount = 0;
  }
  if (vkCreateInstance(&createInfo, NULL, &app->instance) != VK_SUCCESS) {
    printf("failed to create instance\n");
    exit(-1);
  }

  free(extensions);
}
void pickPhysicalDevice() {
  uint32_t deviceCount = 0;
  vkEnumeratePhysicalDevices(app->instance, &deviceCount, NULL);

  if (deviceCount == 0) {
    throw("failed to find physical devices\n");
  }

  VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
  int deviceScore = 0;
  VkPhysicalDevice *devices = malloc(sizeof(VkPhysicalDevice) * deviceCount);
  vkEnumeratePhysicalDevices(app->instance, &deviceCount, devices);

  for (uint32_t i = 0; i < deviceCount; i++) {
    int devScore = rateDeviceSuitabilty(devices[i]);
    if (devScore >= deviceScore) {
      physicalDevice = devices[i];
      deviceScore = devScore;
    }
  }

  if (physicalDevice == VK_NULL_HANDLE) {
    throw("failed to find suitable GPU\n");
  }
  app->physicalDevice = physicalDevice;
  free(devices);
}
void createLogicalDevice() {
  QueueFamilyIndices indices = findQueueFamilies(app->physicalDevice);
  int queueCount = 0;
  if (indices.presentFamily == indices.graphicsFamily) {
    queueCount = 1;
  } else {
    queueCount = 2;
  }
  VkDeviceQueueCreateInfo *queueCreateInfos = malloc(sizeof(VkDeviceQueueCreateInfo) * queueCount);

  float queuePriority = 1.0f;
  // dodgy implementation
  for (int i = 0; i < queueCount; i++) {
    VkDeviceQueueCreateInfo queueCreateInfo = {0};
    queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueCreateInfo.queueFamilyIndex = i == 0 ? indices.graphicsFamily : indices.presentFamily;
    queueCreateInfo.queueCount = 1;
    queueCreateInfo.pQueuePriorities = &queuePriority;
    queueCreateInfos[i] = queueCreateInfo;
  }

  VkPhysicalDeviceVulkan13Features features13 = {0};
  features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
  features13.dynamicRendering = VK_TRUE;
  features13.synchronization2 = VK_TRUE;

  VkPhysicalDeviceVulkan11Features features11 = {0};
  features11.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES;
  features11.shaderDrawParameters = VK_TRUE;
  features11.pNext = &features13;

  VkPhysicalDeviceFeatures2 features2 = {0};
  features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
  features2.features.samplerAnisotropy = VK_TRUE;
  features2.pNext = &features11;

  VkDeviceCreateInfo createInfo = {0};
  createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  createInfo.pNext = &features2;
  createInfo.pQueueCreateInfos = queueCreateInfos;
  createInfo.queueCreateInfoCount = queueCount;
  createInfo.enabledExtensionCount = deviceExtensionCount;
  createInfo.ppEnabledExtensionNames = requiredDeviceExtension;

  if (vkCreateDevice(app->physicalDevice, &createInfo, NULL, &app->device) != VK_SUCCESS) {
    throw("failed to create logical device \n");
  }
  vkGetDeviceQueue(app->device, indices.graphicsFamily, 0, &app->graphicsQueue);
  vkGetDeviceQueue(app->device, indices.presentFamily, 0, &app->presentQueue);
  free(queueCreateInfos);
}
void createSwapChain() {
  VkSurfaceCapabilitiesKHR surfaceCapabilities = {0};
  vkGetPhysicalDeviceSurfaceCapabilitiesKHR(app->physicalDevice, app->surface, &surfaceCapabilities);
  app->swapChainExtent = chooseSwapExtent(surfaceCapabilities);

  uint32_t presentModeCount = 0;
  vkGetPhysicalDeviceSurfacePresentModesKHR(app->physicalDevice, app->surface, &presentModeCount, NULL);
  VkPresentModeKHR *avaliablePresentModes = malloc(sizeof(VkPresentModeKHR) * presentModeCount);
  vkGetPhysicalDeviceSurfacePresentModesKHR(app->physicalDevice, app->surface, &presentModeCount,
                                            avaliablePresentModes);

  uint32_t surfaceFormatCount = 0;
  vkGetPhysicalDeviceSurfaceFormatsKHR(app->physicalDevice, app->surface, &surfaceFormatCount, NULL);
  VkSurfaceFormatKHR *avaliableSurfaceFormats = malloc(sizeof(VkSurfaceFormatKHR) * surfaceFormatCount);
  vkGetPhysicalDeviceSurfaceFormatsKHR(app->physicalDevice, app->surface, &surfaceFormatCount, avaliableSurfaceFormats);
  app->swapChainSurfaceFormat = chooseSwapSurfaceFormat(avaliableSurfaceFormats, surfaceFormatCount);

  uint32_t minImageCount = chooseSwapMinImageCount(surfaceCapabilities);
  app->swapChainImageCount = minImageCount;
  app->swapChainImages = malloc(sizeof(VkImage) * minImageCount);

  // printf("actual image count %u\n", app->swapChainImageCount);
  VkSwapchainCreateInfoKHR swapChainCreateInfo = {0};
  swapChainCreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  swapChainCreateInfo.surface = app->surface;
  swapChainCreateInfo.minImageCount = minImageCount;
  swapChainCreateInfo.imageFormat = app->swapChainSurfaceFormat.format;
  swapChainCreateInfo.imageColorSpace = app->swapChainSurfaceFormat.colorSpace;
  swapChainCreateInfo.imageExtent = app->swapChainExtent;
  swapChainCreateInfo.imageArrayLayers = 1;
  swapChainCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  swapChainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  swapChainCreateInfo.preTransform = surfaceCapabilities.currentTransform;
  swapChainCreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  swapChainCreateInfo.presentMode = chooseSwapPresentMode(avaliablePresentModes, presentModeCount);
  swapChainCreateInfo.clipped = true;
  swapChainCreateInfo.oldSwapchain = NULL;

  vkCreateSwapchainKHR(app->device, &swapChainCreateInfo, NULL, &app->swapChain);
  vkGetSwapchainImagesKHR(app->device, app->swapChain, &app->swapChainImageCount, NULL);
  app->swapChainImages = realloc(app->swapChainImages, sizeof(VkImage) * app->swapChainImageCount);
  vkGetSwapchainImagesKHR(app->device, app->swapChain, &app->swapChainImageCount, app->swapChainImages);

  free(avaliableSurfaceFormats);
  free(avaliablePresentModes);
}
void createImageViews() {
  app->swapChainImageViewCount = app->swapChainImageCount;
  app->swapChainImageViews = malloc(sizeof(VkImageView) * app->swapChainImageViewCount);
  for (uint32_t i = 0; i < app->swapChainImageCount; i++) {
    app->swapChainImageViews[i] = createImageView(&app->swapChainImages[i], app->swapChainSurfaceFormat.format, VK_IMAGE_ASPECT_COLOR_BIT);
  }
}
void createDescriptorSetLayout(Object* o) {

  VkDescriptorSetLayoutBinding bindings[5];
  u32 bindingCount = 0;

  bindings[bindingCount].binding = 0;
  bindings[bindingCount].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  bindings[bindingCount].descriptorCount = 1;
  bindings[bindingCount].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
  bindingCount++;

  if(o->ssbo.size > 0){
    bindings[bindingCount].binding = bindingCount;
    bindings[bindingCount].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    bindings[bindingCount].descriptorCount = 1;
    bindings[bindingCount].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    bindingCount++;
  }
  if(o->textures.count > 0){
    bindings[bindingCount].binding = bindingCount;
    bindings[bindingCount].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    bindings[bindingCount].descriptorCount = o->textures.count;
    bindings[bindingCount].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    bindingCount++;
  }

  VkDescriptorSetLayoutCreateInfo createInfo = {0};
  createInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
  createInfo.bindingCount = bindingCount;
  createInfo.pBindings = bindings;

  vkCreateDescriptorSetLayout(app->device, &createInfo, VK_NULL_HANDLE, &o->pipeline.descriptorSetLayout);
}
void createDescriptorPools(Object* o) {
  VkDescriptorPoolSize poolSizes[5];
  u32 poolCount = 0;
  poolSizes[poolCount].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  poolSizes[poolCount].descriptorCount = FRAMES_IN_FLIGHT;
  poolCount++;

  if(o->ssbo.size > 0){
    poolSizes[poolCount].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    poolSizes[poolCount].descriptorCount = FRAMES_IN_FLIGHT;
    poolCount++;
  }
  if(o->textures.count > 0){
    poolSizes[poolCount].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSizes[poolCount].descriptorCount = o->textures.count * FRAMES_IN_FLIGHT;
    poolCount++;
  }

  VkDescriptorPoolCreateInfo pInfo = {0};
  pInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
  pInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
  pInfo.maxSets = FRAMES_IN_FLIGHT;
  pInfo.poolSizeCount = poolCount;
  pInfo.pPoolSizes = poolSizes;

  vkCreateDescriptorPool(app->device, &pInfo, VK_NULL_HANDLE, &o->pipeline.descriptorPool);
}
void createDescriptorSets(Object* obj) {
  VkDescriptorSetLayout layouts[FRAMES_IN_FLIGHT];
  for (int i = 0; i < FRAMES_IN_FLIGHT; i++) {
    layouts[i] = obj->pipeline.descriptorSetLayout;
  }
  VkDescriptorSetAllocateInfo allocInfo = {0};
  allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
  allocInfo.descriptorPool = obj->pipeline.descriptorPool;
  allocInfo.descriptorSetCount = FRAMES_IN_FLIGHT;
  allocInfo.pSetLayouts = layouts;

  vkAllocateDescriptorSets(app->device, &allocInfo, obj->pipeline.descriptorSets);

  for (int i = 0; i < FRAMES_IN_FLIGHT; i++) {
    u32 totalDescriptorCount = 1;
    VkDescriptorBufferInfo storageInfo;
    VkDescriptorImageInfo samplerInfo[10];

    VkDescriptorBufferInfo uboInfo = {
        .buffer = obj->ubo.buffer[i],
        .offset = 0,
        .range = obj->ubo.size,
      };

    if(obj->ssbo.size > 0){
      storageInfo = (VkDescriptorBufferInfo){
        .buffer = obj->ssbo.buffer[i],
        .offset = 0,
        .range = VK_WHOLE_SIZE,
      };
      totalDescriptorCount++;
    }
    if(obj->textures.count){
      for(int i = 0; i < obj->textures.count; i++){
        Texture* texture = arr_get(&obj->textures, i);
        samplerInfo[i] = (VkDescriptorImageInfo){
          .sampler = texture->sampler,
          .imageView = texture->imageView,
          .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        };
      }
      totalDescriptorCount++;
    }

    u32 writeIndex = 0;
    VkWriteDescriptorSet descriptorWrites[5] = {0};
    descriptorWrites[writeIndex].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    descriptorWrites[writeIndex].dstSet = obj->pipeline.descriptorSets[i];
    descriptorWrites[writeIndex].dstBinding = 0;
    descriptorWrites[writeIndex].dstArrayElement = 0;
    descriptorWrites[writeIndex].descriptorCount = 1;
    descriptorWrites[writeIndex].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    descriptorWrites[writeIndex].pBufferInfo = &uboInfo;
    writeIndex++;

    if(obj->ssbo.size > 0){
      descriptorWrites[writeIndex].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
      descriptorWrites[writeIndex].dstSet = obj->pipeline.descriptorSets[i];
      descriptorWrites[writeIndex].dstBinding = writeIndex;
      descriptorWrites[writeIndex].dstArrayElement = 0;
      descriptorWrites[writeIndex].descriptorCount = 1;
      descriptorWrites[writeIndex].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
      descriptorWrites[writeIndex].pBufferInfo = &storageInfo;
      writeIndex++;
    }
    if(obj->textures.count > 0){
      descriptorWrites[writeIndex].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
      descriptorWrites[writeIndex].dstSet = obj->pipeline.descriptorSets[i];
      descriptorWrites[writeIndex].dstBinding = writeIndex;
      descriptorWrites[writeIndex].dstArrayElement = 0;
      descriptorWrites[writeIndex].descriptorCount = obj->textures.count;
      descriptorWrites[writeIndex].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
      descriptorWrites[writeIndex].pImageInfo = samplerInfo;
      writeIndex++;
    }

    vkUpdateDescriptorSets(app->device, totalDescriptorCount, descriptorWrites, 0, NULL);
  }
}
void createGraphicsPipeline(Object* obj, char* shaderPath) {
  size_t codeSize;
  char *shaderCode = readFile(shaderPath, &codeSize);
  printf("shader code size %zu \n", codeSize);
  VkShaderModule shader = createShaderModule(shaderCode, codeSize);

  VkPipelineShaderStageCreateInfo vertShaderStageInfo = {0};
  vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
  vertShaderStageInfo.module = shader;
  vertShaderStageInfo.pName = "vertMain";

  VkPipelineShaderStageCreateInfo fragShaderStageInfo = {0};
  fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
  fragShaderStageInfo.module = shader;
  fragShaderStageInfo.pName = "fragMain";

  VkPipelineShaderStageCreateInfo shaderStages[] = {vertShaderStageInfo, fragShaderStageInfo};

  VkPipelineVertexInputStateCreateInfo vertexInputInfo = {0};
  vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
  vertexInputInfo.vertexBindingDescriptionCount = 1;
  vertexInputInfo.vertexAttributeDescriptionCount = obj->vertexData.atrribDescriptionCount;
  vertexInputInfo.pVertexAttributeDescriptions = obj->vertexData.attribs;
  vertexInputInfo.pVertexBindingDescriptions = &obj->vertexData.bindingDescription;
  VkPipelineInputAssemblyStateCreateInfo inputAssembly = {0};
  inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
  inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  VkPipelineViewportStateCreateInfo viewportState = {0};
  viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
  viewportState.viewportCount = 1;
  viewportState.scissorCount = 1;

  VkPipelineRasterizationStateCreateInfo rasterizer = {0};
  rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
  rasterizer.depthClampEnable = VK_FALSE;
  rasterizer.rasterizerDiscardEnable = VK_FALSE;
  rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
  rasterizer.cullMode = VK_CULL_MODE_NONE;
  rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
  rasterizer.depthClampEnable = VK_FALSE;
  rasterizer.lineWidth = 1.0f;

  VkPipelineMultisampleStateCreateInfo multisampling = {0};
  multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
  multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
  multisampling.sampleShadingEnable = VK_FALSE;

  VkPipelineColorBlendAttachmentState colorBlendAttachment = {0};
  colorBlendAttachment.blendEnable = VK_FALSE;
  colorBlendAttachment.colorWriteMask =
      VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

  VkPipelineColorBlendStateCreateInfo colorBlending = {0};
  colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
  colorBlending.logicOpEnable = VK_FALSE;
  colorBlending.logicOp = VK_LOGIC_OP_COPY;
  colorBlending.attachmentCount = 1;
  colorBlending.pAttachments = &colorBlendAttachment;

  VkPipelineDepthStencilStateCreateInfo depthStencil = {0};
  depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
  depthStencil.depthTestEnable = VK_TRUE;
  depthStencil.depthWriteEnable = VK_TRUE;
  depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
  depthStencil.depthBoundsTestEnable = VK_FALSE;
  depthStencil.stencilTestEnable = VK_FALSE;

  VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo dynamicState = {0};
  dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
  dynamicState.dynamicStateCount = 2;
  dynamicState.pDynamicStates = dynamicStates;

  VkPipelineLayoutCreateInfo pipelineLayoutInfo = {0};
  pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
  pipelineLayoutInfo.pushConstantRangeCount = 0;
  pipelineLayoutInfo.pSetLayouts = &obj->pipeline.descriptorSetLayout;
  pipelineLayoutInfo.setLayoutCount = 1;

  vkCreatePipelineLayout(app->device, &pipelineLayoutInfo, NULL, &obj->pipeline.layout);

  VkFormat depthFormat = findDepthFormat();

  VkPipelineRenderingCreateInfo pipelineRenderingCreateInfo = {0};
  pipelineRenderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
  pipelineRenderingCreateInfo.colorAttachmentCount = 1;
  pipelineRenderingCreateInfo.depthAttachmentFormat = depthFormat,
  pipelineRenderingCreateInfo.pColorAttachmentFormats = &app->swapChainSurfaceFormat.format;

  VkGraphicsPipelineCreateInfo graphicsPipelineCreateInfo = {0};
  graphicsPipelineCreateInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
  graphicsPipelineCreateInfo.stageCount = 2;
  graphicsPipelineCreateInfo.pStages = shaderStages;
  graphicsPipelineCreateInfo.pVertexInputState = &vertexInputInfo;
  graphicsPipelineCreateInfo.pViewportState = &viewportState;
  graphicsPipelineCreateInfo.pInputAssemblyState = &inputAssembly;
  graphicsPipelineCreateInfo.pRasterizationState = &rasterizer;
  graphicsPipelineCreateInfo.pMultisampleState = &multisampling;
  graphicsPipelineCreateInfo.pColorBlendState = &colorBlending;
  graphicsPipelineCreateInfo.pDynamicState = &dynamicState;
  graphicsPipelineCreateInfo.pDepthStencilState = &depthStencil;
  graphicsPipelineCreateInfo.layout = obj->pipeline.layout;
  graphicsPipelineCreateInfo.renderPass = NULL;
  graphicsPipelineCreateInfo.pNext = &pipelineRenderingCreateInfo;

  vkCreateGraphicsPipelines(
    app->device, 
    VK_NULL_HANDLE, 
    1, 
    &graphicsPipelineCreateInfo, 
    VK_NULL_HANDLE,
    &obj->pipeline.pipeline
  );
  free(shaderCode);
}
void createCommandPool() {
  VkCommandPoolCreateInfo poolInfo = {0};
  poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  poolInfo.queueFamilyIndex = app->queueIndex;

  vkCreateCommandPool(app->device, &poolInfo, VK_NULL_HANDLE, &app->commandPool);
}
void createCommandBuffers() {
  VkCommandBufferAllocateInfo allocInfo = {0};
  allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  allocInfo.commandPool = app->commandPool;
  allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  allocInfo.commandBufferCount = 2;

  vkAllocateCommandBuffers(app->device, &allocInfo, app->commandBuffers);
}
void copyBuffer(VkBuffer src, VkBuffer dst, VkDeviceSize size) {
  VkCommandBuffer copyCommandBuffer = beginSingleTimeCommands();

  VkBufferCopy copyRegion = {0};
  copyRegion.size = size;
  copyRegion.srcOffset = 0;
  copyRegion.dstOffset = 0;
  vkCmdCopyBuffer(copyCommandBuffer, src, dst, 1, &copyRegion);

  endSingleTimeCommands(&copyCommandBuffer);
}
SSBO createStorageBuffer(u32 allocSize){
  SSBO result = {0};
  for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; i++) {
    BufferPlusMemory storageBuffer = createBuffer(
        allocSize, 
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
        );
    vkMapMemory(app->device, storageBuffer.memory, 0, allocSize, 0, &result.storageMemoryMapped[i]);
    result.buffer[i] = storageBuffer.buffer;
    result.bufferMemory[i] = storageBuffer.memory;
    result.size = allocSize;
  }
  return result;
}
void createVertexBuffer(VkBuffer* buffer, VkDeviceMemory *bufferMemory, Array *vertices) {
  VkDeviceSize allocSize = vertices->element_size* vertices->count;
  printf("buffer count %lu\n", allocSize);
  BufferPlusMemory stagingBuffer =
      createBuffer(allocSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

  void *data;
  vkMapMemory(app->device, stagingBuffer.memory, 0, allocSize, 0, &data);
  memcpy(data, vertices->data, allocSize);
  vkUnmapMemory(app->device, stagingBuffer.memory);

  BufferPlusMemory vertexBuffer =
      createBuffer(allocSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  copyBuffer(stagingBuffer.buffer, vertexBuffer.buffer, allocSize);
  *bufferMemory = vertexBuffer.memory;
  *buffer = vertexBuffer.buffer;
}
void createIndexBuffer(VkBuffer* buffer, VkDeviceMemory *bufferMemory, Array *indices) {
  VkDeviceSize bufferSize = indices->count * indices->element_size;
  BufferPlusMemory stagingBuffer =
      createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                   VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
  void *data;
  vkMapMemory(app->device, stagingBuffer.memory, 0, bufferSize, 0, &data);
  memcpy(data, indices->data, bufferSize);
  vkUnmapMemory(app->device, stagingBuffer.memory);

  BufferPlusMemory indexBuffer =
      createBuffer(bufferSize, VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                   VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  copyBuffer(stagingBuffer.buffer, indexBuffer.buffer, bufferSize);
  *bufferMemory = indexBuffer.memory;
  *buffer = indexBuffer.buffer;
}
void createTextureImage(VkImage* image, VkDeviceMemory* imageMemory, char* image_path, VkFormat format) {
  int texWidth = 0;
  int texHeight = 0; 
  int texChannels = 0;
  stbi_set_flip_vertically_on_load(true);
  stbi_uc *pixels = stbi_load(image_path, &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);
  if (!pixels) {
    printf("%s\n", image_path);
    throw("failed to load texture image\n");
  }
  VkDeviceSize imageSize = texWidth * texHeight * 4;
  

  BufferPlusMemory stagingBuffer =
      createBuffer(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                   VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
  void *data;
  vkMapMemory(app->device, stagingBuffer.memory, 0, imageSize, 0, &data);
  memcpy(data, pixels, imageSize);

  vkUnmapMemory(app->device, stagingBuffer.memory);
  stbi_image_free(pixels);

  ImagePlusMemory i = createImage(texWidth, texHeight, format, VK_IMAGE_TILING_OPTIMAL, 
                                   VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  *image = i.image;
  *imageMemory = i.memory;

  VkCommandBuffer cmdBuffer = beginSingleTimeCommands();
  transitionImageLayout(&cmdBuffer, image,VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
  copyBufferToImage(&cmdBuffer, &stagingBuffer.buffer, image, texWidth, texHeight);
  transitionImageLayout(&cmdBuffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
  endSingleTimeCommands(&cmdBuffer);

}
void createTextureImageView(VkImageView* imageView, VkImage* image, VkFormat format){
  *imageView = createImageView(image, format, VK_IMAGE_ASPECT_COLOR_BIT);
}
void createTextureSampler(VkSampler* texSampler){
  VkPhysicalDeviceProperties properties;
  vkGetPhysicalDeviceProperties(app->physicalDevice, &properties);
  VkSamplerCreateInfo samplerInfo = {
    .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
    .magFilter = VK_FILTER_LINEAR,
    .minFilter = VK_FILTER_LINEAR,
    .mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
    .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
    .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
    .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
    .anisotropyEnable = VK_TRUE,
    .maxAnisotropy = properties.limits.maxSamplerAnisotropy,
    .compareEnable = VK_FALSE,
    .compareOp = VK_COMPARE_OP_ALWAYS,
  };
  samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
  samplerInfo.unnormalizedCoordinates = VK_FALSE;
  samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
  samplerInfo.mipLodBias = 0.0f;
  samplerInfo.minLod = 0.0f;
  samplerInfo.maxLod = 0.0f;

  vkCreateSampler(app->device, &samplerInfo, NULL, texSampler);

}
void createDepthResources() { 
  VkFormat depthFormat = findDepthFormat(); 
  ImagePlusMemory image = createImage(
      app->swapChainExtent.width, 
      app->swapChainExtent.height, 
      depthFormat, 
      VK_IMAGE_TILING_OPTIMAL, 
      VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
      );
  app->depthImage = image.image;
  app->depthImageMemory = image.memory;
  app->depthImageView = createImageView(&app->depthImage, depthFormat, VK_IMAGE_ASPECT_DEPTH_BIT);

}
void createUniformBuffers(VkBuffer* buffers, VkDeviceMemory *bufferMemory, void** memoryMapped, u32 size) {
  for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; i++) {
    VkDeviceSize bufferSize = size;
    BufferPlusMemory buffer = createBuffer(bufferSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                                        VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
    vkMapMemory(app->device, buffer.memory, 0, bufferSize, 0, &memoryMapped[i]);
    buffers[i] = buffer.buffer;
    bufferMemory[i] = buffer.memory;
  }
}
void createSyncObjects() {
  VkSemaphoreCreateInfo semCreateInfo = {0};
  semCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
  VkFenceCreateInfo fenceCreateInfo = {0};
  fenceCreateInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  fenceCreateInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

  vkCreateSemaphore(app->device, &semCreateInfo, VK_NULL_HANDLE, &app->presentCompleteSemaphore[0]);
  vkCreateSemaphore(app->device, &semCreateInfo, VK_NULL_HANDLE, &app->presentCompleteSemaphore[1]);

  vkCreateSemaphore(app->device, &semCreateInfo, VK_NULL_HANDLE, &app->renderFinishedSemaphore[0]);
  vkCreateSemaphore(app->device, &semCreateInfo, VK_NULL_HANDLE, &app->renderFinishedSemaphore[1]);

  vkCreateFence(app->device, &fenceCreateInfo, VK_NULL_HANDLE, &app->inFlightFences[0]);
  vkCreateFence(app->device, &fenceCreateInfo, VK_NULL_HANDLE, &app->inFlightFences[1]);
}
void cleanupSwapchain() {
  for (int i = 0; i < app->swapChainImageViewCount; i++) {
    vkDestroyImageView(app->device, app->swapChainImageViews[i], VK_NULL_HANDLE);
  }
  vkDestroySwapchainKHR(app->device, app->swapChain, VK_NULL_HANDLE);
  free(app->swapChainImages);
  free(app->swapChainImageViews);
  app->swapChainImageViews = NULL;
  app->swapChainImages = NULL;
}
void recreateSwapchain() {
  int width = 0;
  int height = 0;
  glfwGetFramebufferSize(app->window, &width, &height);
  while ((width == 0 || height == 0) && !glfwWindowShouldClose(app->window)) {
    glfwGetFramebufferSize(app->window, &width, &height);
    glfwWaitEvents();
  }
  if (glfwWindowShouldClose(app->window)) {
    return;
  }

  vkDeviceWaitIdle(app->device);
  cleanupSwapchain();
  createSwapChain();
  createImageViews();
  createDepthResources();
}
void recordCommandBuffer(uint32_t imageIndex) {
  VkCommandBufferBeginInfo bInfo = {0};
  bInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  vkBeginCommandBuffer(app->commandBuffers[app->frameIndex], &bInfo);

  transition_image_layout(
      app->swapChainImages[imageIndex],
      VK_IMAGE_LAYOUT_UNDEFINED,
      VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
      (VkAccessFlags){}, 
      VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
      VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
      VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
      VK_IMAGE_ASPECT_COLOR_BIT
  );

  transition_image_layout(
      app->depthImage,
      VK_IMAGE_LAYOUT_UNDEFINED,
      VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
      VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
      VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
      VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | 
        VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
      VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | 
        VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
      VK_IMAGE_ASPECT_DEPTH_BIT
  );

  VkClearValue clearColor = {.color = {.float32 = 
    {globals.clearColour.r, globals.clearColour.g, globals.clearColour.b}}};
  VkClearValue clearDepth = {.depthStencil = {.depth = 1.0f, .stencil = 0}};

  VkRenderingAttachmentInfo attachmentInfo = {0};
  attachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
  attachmentInfo.imageView = app->swapChainImageViews[imageIndex];
  attachmentInfo.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  attachmentInfo.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  attachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  attachmentInfo.clearValue = clearColor;

  VkRenderingAttachmentInfo depthAttachmentInfo = {0};
  depthAttachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
  depthAttachmentInfo.imageView = app->depthImageView, 
  depthAttachmentInfo.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
  depthAttachmentInfo.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  depthAttachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  depthAttachmentInfo.clearValue = clearDepth;

  VkRenderingInfo renderingInfo = {0};
  renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
  renderingInfo.renderArea = (VkRect2D){.offset = {0, 0}, .extent = app->swapChainExtent};
  renderingInfo.layerCount = 1;
  renderingInfo.colorAttachmentCount = 1;
  renderingInfo.pColorAttachments = &attachmentInfo;
  renderingInfo.pDepthAttachment = &depthAttachmentInfo;

  VkViewport viewport = {0};
  viewport.width = (float)app->swapChainExtent.width;
  viewport.height = -(float)(app->swapChainExtent.height);
  viewport.x = 0.0f;
  viewport.y = (float)app->swapChainExtent.height;
  viewport.minDepth = 0.0f;
  viewport.maxDepth = 1.0f;
  VkRect2D scissor = {0};
  scissor.extent = app->swapChainExtent;
  VkDeviceSize offsets[] = {0};

  VkCommandBuffer b = app->commandBuffers[app->frameIndex];


  vkCmdBeginRendering(b, &renderingInfo);
  for(int i = 0; i < app->objects.count; i++){
    Object* o = arr_get(&app->objects, i);
    vkCmdBindPipeline (b,VK_PIPELINE_BIND_POINT_GRAPHICS, o->pipeline.pipeline);
    vkCmdSetViewport(b, 0, 1, &viewport);
    vkCmdSetScissor(b,0, 1, &scissor);
    vkCmdBindVertexBuffers(b,0, 1, &o->vertexData.vertexBuffer, offsets);
    vkCmdBindIndexBuffer(b, o->vertexData.indexBuffer, 0, VK_INDEX_TYPE_UINT32);
    vkCmdBindDescriptorSets(b, VK_PIPELINE_BIND_POINT_GRAPHICS, o->pipeline.layout, 0,
                            1, &o->pipeline.descriptorSets[app->frameIndex], 0, VK_NULL_HANDLE);
    vkCmdDrawIndexed(b, o->vertexData.indices.count, o->instanceCount, 0, 0, 0);
  }
  vkCmdEndRendering(b);

  transition_image_layout(
      app->swapChainImages[imageIndex], 
      VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
      VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, (VkAccessFlags){},
      VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, 
      VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT,
      VK_IMAGE_ASPECT_COLOR_BIT
      );

  vkEndCommandBuffer(app->commandBuffers[app->frameIndex]);
}
void drawFrame() {
  VkResult f_result = vkWaitForFences(app->device, 1, &app->inFlightFences[app->frameIndex], VK_TRUE, UINT32_MAX);
  if (f_result != VK_SUCCESS) {
    throw("failed to wait for fences\n");
  }

  for(int i = 0; i < app->objects.count; i++){
    Object* o = arr_get(&app->objects, i);
    o->uboUpdate(o);
  }

  uint32_t imageIndex;
  VkResult result = vkAcquireNextImageKHR(app->device, app->swapChain, UINT32_MAX,
                                          app->presentCompleteSemaphore[app->frameIndex], VK_NULL_HANDLE, &imageIndex);
  if (result == VK_ERROR_OUT_OF_DATE_KHR) {
    recreateSwapchain();
    return;
  }

  vkResetFences(app->device, 1, &app->inFlightFences[app->frameIndex]);
  recordCommandBuffer(imageIndex);
  vkQueueWaitIdle(app->presentQueue);

  VkPipelineStageFlags waitDestinationStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  VkSubmitInfo submitInfo = {0};
  submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  submitInfo.waitSemaphoreCount = 1;
  submitInfo.pWaitSemaphores = &app->presentCompleteSemaphore[app->frameIndex];
  submitInfo.pWaitDstStageMask = &waitDestinationStageMask;
  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers = &app->commandBuffers[app->frameIndex];
  submitInfo.signalSemaphoreCount = 1;
  submitInfo.pSignalSemaphores = &app->renderFinishedSemaphore[app->frameIndex];

  vkQueueSubmit(app->graphicsQueue, 1, &submitInfo, app->inFlightFences[app->frameIndex]);
  VkPresentInfoKHR presentInfoKHR = {0};
  presentInfoKHR.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
  presentInfoKHR.waitSemaphoreCount = 1;
  presentInfoKHR.pWaitSemaphores = &app->renderFinishedSemaphore[app->frameIndex];
  presentInfoKHR.swapchainCount = 1;
  presentInfoKHR.pSwapchains = &app->swapChain;
  presentInfoKHR.pImageIndices = &imageIndex;

  result = vkQueuePresentKHR(app->presentQueue, &presentInfoKHR);

  if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || app->framebufferResized) {
    recreateSwapchain();
    app->framebufferResized = false;
  }
  app->frameIndex = (app->frameIndex + 1) % FRAMES_IN_FLIGHT;
}
void initVulkan() {
  app = malloc(sizeof(Vulkan_App));
  app->objects = arr_create(sizeof(Object));
  app->framebufferResized = false;
  app->inFlightFences = malloc(sizeof(VkFence) * FRAMES_IN_FLIGHT);
  app->presentCompleteSemaphore = malloc(sizeof(VkSemaphore) * FRAMES_IN_FLIGHT);
  app->renderFinishedSemaphore = malloc(sizeof(VkSemaphore) * FRAMES_IN_FLIGHT);
  app->commandBuffers = malloc(sizeof(VkCommandBuffer) * FRAMES_IN_FLIGHT);
  app->frameIndex = 0;
  initWindow(800, 600, mouse_callback);
  createInstance();
  createSurface();
  pickPhysicalDevice();
  createLogicalDevice();
  createSwapChain();
  createImageViews();
  createCommandPool();
  createDepthResources();
  createCommandBuffers();
  createSyncObjects();
}
void cleanup() {
  cleanupSwapchain();
  vkDestroySurfaceKHR(app->instance, app->surface, NULL);
  vkDestroyDevice(app->device, NULL);
  vkDestroyInstance(app->instance, NULL);
  glfwDestroyWindow(app->window);
  glfwTerminate();
  free(app->presentCompleteSemaphore);
  free(app->inFlightFences);
  free(app->renderFinishedSemaphore);
  free(app->commandBuffers);
  free(app);
}

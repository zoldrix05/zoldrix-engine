#include "vulkan_faults.h"
namespace Faults {
std::string operation;
int occurrence = 1, hits = 0, live = 0;
bool noMemory = false, noAnisotropy = false;
float anisotropyLimit = 0;
VkSamplerCreateInfo lastSampler{};
void Reset(const char *name, int nth) {
  operation = name; occurrence = nth; hits = 0;
  noMemory = noAnisotropy = false; anisotropyLimit = 0;
}
bool Fail(const char *name) { return operation == name && ++hits == occurrence; }
}
extern "C" {
VKAPI_ATTR VkResult VKAPI_CALL __real_vkCreateBuffer(VkDevice d, const VkBufferCreateInfo *i, const VkAllocationCallbacks *a, VkBuffer *o);
VKAPI_ATTR VkResult VKAPI_CALL __wrap_vkCreateBuffer(VkDevice d, const VkBufferCreateInfo *i, const VkAllocationCallbacks *a, VkBuffer *o) {
  if (Faults::Fail("vkCreateBuffer")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
  VkResult result = __real_vkCreateBuffer(d,i,a,o);
  if (result == VK_SUCCESS) ++Faults::live;
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL __real_vkAllocateMemory(VkDevice d, const VkMemoryAllocateInfo *i, const VkAllocationCallbacks *a, VkDeviceMemory *o);
VKAPI_ATTR VkResult VKAPI_CALL __wrap_vkAllocateMemory(VkDevice d, const VkMemoryAllocateInfo *i, const VkAllocationCallbacks *a, VkDeviceMemory *o) {
  if (Faults::Fail("vkAllocateMemory")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
  VkResult result = __real_vkAllocateMemory(d,i,a,o);
  if (result == VK_SUCCESS) ++Faults::live;
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL __real_vkBindBufferMemory(VkDevice d, VkBuffer b, VkDeviceMemory m, VkDeviceSize s);
VKAPI_ATTR VkResult VKAPI_CALL __wrap_vkBindBufferMemory(VkDevice d, VkBuffer b, VkDeviceMemory m, VkDeviceSize s) {
  if (Faults::Fail("vkBindBufferMemory")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
  VkResult result = __real_vkBindBufferMemory(d,b,m,s);
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL __real_vkMapMemory(VkDevice d, VkDeviceMemory m, VkDeviceSize o, VkDeviceSize s, VkMemoryMapFlags f, void **p);
VKAPI_ATTR VkResult VKAPI_CALL __wrap_vkMapMemory(VkDevice d, VkDeviceMemory m, VkDeviceSize o, VkDeviceSize s, VkMemoryMapFlags f, void **p) {
  if (Faults::Fail("vkMapMemory")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
  VkResult result = __real_vkMapMemory(d,m,o,s,f,p);
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL __real_vkCreateImage(VkDevice d, const VkImageCreateInfo *i, const VkAllocationCallbacks *a, VkImage *o);
VKAPI_ATTR VkResult VKAPI_CALL __wrap_vkCreateImage(VkDevice d, const VkImageCreateInfo *i, const VkAllocationCallbacks *a, VkImage *o) {
  if (Faults::Fail("vkCreateImage")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
  VkResult result = __real_vkCreateImage(d,i,a,o);
  if (result == VK_SUCCESS) ++Faults::live;
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL __real_vkBindImageMemory(VkDevice d, VkImage i, VkDeviceMemory m, VkDeviceSize s);
VKAPI_ATTR VkResult VKAPI_CALL __wrap_vkBindImageMemory(VkDevice d, VkImage i, VkDeviceMemory m, VkDeviceSize s) {
  if (Faults::Fail("vkBindImageMemory")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
  VkResult result = __real_vkBindImageMemory(d,i,m,s);
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL __real_vkAllocateCommandBuffers(VkDevice d, const VkCommandBufferAllocateInfo *i, VkCommandBuffer *o);
VKAPI_ATTR VkResult VKAPI_CALL __wrap_vkAllocateCommandBuffers(VkDevice d, const VkCommandBufferAllocateInfo *i, VkCommandBuffer *o) {
  if (Faults::Fail("vkAllocateCommandBuffers")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
  VkResult result = __real_vkAllocateCommandBuffers(d,i,o);
  if (result == VK_SUCCESS) ++Faults::live;
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL __real_vkBeginCommandBuffer(VkCommandBuffer b, const VkCommandBufferBeginInfo *i);
VKAPI_ATTR VkResult VKAPI_CALL __wrap_vkBeginCommandBuffer(VkCommandBuffer b, const VkCommandBufferBeginInfo *i) {
  if (Faults::Fail("vkBeginCommandBuffer")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
  VkResult result = __real_vkBeginCommandBuffer(b,i);
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL __real_vkEndCommandBuffer(VkCommandBuffer b);
VKAPI_ATTR VkResult VKAPI_CALL __wrap_vkEndCommandBuffer(VkCommandBuffer b) {
  if (Faults::Fail("vkEndCommandBuffer")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
  VkResult result = __real_vkEndCommandBuffer(b);
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL __real_vkCreateFence(VkDevice d, const VkFenceCreateInfo *i, const VkAllocationCallbacks *a, VkFence *o);
VKAPI_ATTR VkResult VKAPI_CALL __wrap_vkCreateFence(VkDevice d, const VkFenceCreateInfo *i, const VkAllocationCallbacks *a, VkFence *o) {
  if (Faults::Fail("vkCreateFence")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
  VkResult result = __real_vkCreateFence(d,i,a,o);
  if (result == VK_SUCCESS) ++Faults::live;
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL __real_vkQueueSubmit(VkQueue q, uint32_t n, const VkSubmitInfo *i, VkFence f);
VKAPI_ATTR VkResult VKAPI_CALL __wrap_vkQueueSubmit(VkQueue q, uint32_t n, const VkSubmitInfo *i, VkFence f) {
  if (Faults::Fail("vkQueueSubmit")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
  VkResult result = __real_vkQueueSubmit(q,n,i,f);
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL __real_vkWaitForFences(VkDevice d, uint32_t n, const VkFence *f, VkBool32 all, uint64_t t);
VKAPI_ATTR VkResult VKAPI_CALL __wrap_vkWaitForFences(VkDevice d, uint32_t n, const VkFence *f, VkBool32 all, uint64_t t) {
  if (Faults::Fail("vkWaitForFences")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
  VkResult result = __real_vkWaitForFences(d,n,f,all,t);
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL __real_vkCreateImageView(VkDevice d, const VkImageViewCreateInfo *i, const VkAllocationCallbacks *a, VkImageView *o);
VKAPI_ATTR VkResult VKAPI_CALL __wrap_vkCreateImageView(VkDevice d, const VkImageViewCreateInfo *i, const VkAllocationCallbacks *a, VkImageView *o) {
  if (Faults::Fail("vkCreateImageView")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
  VkResult result = __real_vkCreateImageView(d,i,a,o);
  if (result == VK_SUCCESS) ++Faults::live;
  return result;
}
VKAPI_ATTR VkResult VKAPI_CALL __real_vkCreateSampler(VkDevice d, const VkSamplerCreateInfo *i, const VkAllocationCallbacks *a, VkSampler *o);
VKAPI_ATTR VkResult VKAPI_CALL __wrap_vkCreateSampler(VkDevice d, const VkSamplerCreateInfo *i, const VkAllocationCallbacks *a, VkSampler *o) {
  Faults::lastSampler = *i;
  if (Faults::Fail("vkCreateSampler")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
  VkResult result = __real_vkCreateSampler(d,i,a,o);
  if (result == VK_SUCCESS) ++Faults::live;
  return result;
}
VKAPI_ATTR void VKAPI_CALL __real_vkDestroyBuffer(VkDevice d, VkBuffer o, const VkAllocationCallbacks *a);
VKAPI_ATTR void VKAPI_CALL __wrap_vkDestroyBuffer(VkDevice d, VkBuffer o, const VkAllocationCallbacks *a) {
  if (o) --Faults::live;
  __real_vkDestroyBuffer(d,o,a);
}
VKAPI_ATTR void VKAPI_CALL __real_vkFreeMemory(VkDevice d, VkDeviceMemory o, const VkAllocationCallbacks *a);
VKAPI_ATTR void VKAPI_CALL __wrap_vkFreeMemory(VkDevice d, VkDeviceMemory o, const VkAllocationCallbacks *a) {
  if (o) --Faults::live;
  __real_vkFreeMemory(d,o,a);
}
VKAPI_ATTR void VKAPI_CALL __real_vkDestroyImage(VkDevice d, VkImage o, const VkAllocationCallbacks *a);
VKAPI_ATTR void VKAPI_CALL __wrap_vkDestroyImage(VkDevice d, VkImage o, const VkAllocationCallbacks *a) {
  if (o) --Faults::live;
  __real_vkDestroyImage(d,o,a);
}
VKAPI_ATTR void VKAPI_CALL __real_vkDestroyFence(VkDevice d, VkFence o, const VkAllocationCallbacks *a);
VKAPI_ATTR void VKAPI_CALL __wrap_vkDestroyFence(VkDevice d, VkFence o, const VkAllocationCallbacks *a) {
  if (o) --Faults::live;
  __real_vkDestroyFence(d,o,a);
}
VKAPI_ATTR void VKAPI_CALL __real_vkDestroyImageView(VkDevice d, VkImageView o, const VkAllocationCallbacks *a);
VKAPI_ATTR void VKAPI_CALL __wrap_vkDestroyImageView(VkDevice d, VkImageView o, const VkAllocationCallbacks *a) {
  if (o) --Faults::live;
  __real_vkDestroyImageView(d,o,a);
}
VKAPI_ATTR void VKAPI_CALL __real_vkDestroySampler(VkDevice d, VkSampler o, const VkAllocationCallbacks *a);
VKAPI_ATTR void VKAPI_CALL __wrap_vkDestroySampler(VkDevice d, VkSampler o, const VkAllocationCallbacks *a) {
  if (o) --Faults::live;
  __real_vkDestroySampler(d,o,a);
}
VKAPI_ATTR void VKAPI_CALL __real_vkFreeCommandBuffers(VkDevice, VkCommandPool, uint32_t, const VkCommandBuffer *);
VKAPI_ATTR void VKAPI_CALL __wrap_vkFreeCommandBuffers(VkDevice d, VkCommandPool p, uint32_t n, const VkCommandBuffer *b) {
  Faults::live -= static_cast<int>(n);
  __real_vkFreeCommandBuffers(d,p,n,b);
}
VKAPI_ATTR void VKAPI_CALL __real_vkGetPhysicalDeviceMemoryProperties(VkPhysicalDevice, VkPhysicalDeviceMemoryProperties *);
VKAPI_ATTR void VKAPI_CALL __wrap_vkGetPhysicalDeviceMemoryProperties(VkPhysicalDevice d, VkPhysicalDeviceMemoryProperties *p) {
  __real_vkGetPhysicalDeviceMemoryProperties(d,p);
  if (Faults::noMemory) p->memoryTypeCount = 0;
}
VKAPI_ATTR void VKAPI_CALL __real_vkGetPhysicalDeviceFeatures(VkPhysicalDevice, VkPhysicalDeviceFeatures *);
VKAPI_ATTR void VKAPI_CALL __wrap_vkGetPhysicalDeviceFeatures(VkPhysicalDevice d, VkPhysicalDeviceFeatures *p) {
  __real_vkGetPhysicalDeviceFeatures(d,p);
  if (Faults::noAnisotropy) p->samplerAnisotropy = VK_FALSE;
}
VKAPI_ATTR void VKAPI_CALL __real_vkGetPhysicalDeviceProperties(VkPhysicalDevice, VkPhysicalDeviceProperties *);
VKAPI_ATTR void VKAPI_CALL __wrap_vkGetPhysicalDeviceProperties(VkPhysicalDevice d, VkPhysicalDeviceProperties *p) {
  __real_vkGetPhysicalDeviceProperties(d,p);
  if (Faults::anisotropyLimit > 0) p->limits.maxSamplerAnisotropy = Faults::anisotropyLimit;
}
}

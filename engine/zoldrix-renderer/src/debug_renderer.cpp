#include <array>
#include <cmath>
#include <cstring>
#include <iostream>
#include <zoldrix/math/math.h>
#include <zoldrix/renderer/debug_renderer.h>
#include <zoldrix/renderer/vk_shader.h>

namespace Zoldrix::Renderer {
// ══════════════════════════════════════
//  Init / Shutdown
// ══════════════════════════════════════

bool DebugRenderer::Init(VkDevice device, VkPhysicalDevice physicalDevice,
                         VkRenderPass renderPass, uint32_t maxVertices) {
  if (maxVertices == 0 || !CreateDescriptors(device, physicalDevice) ||
      !CreateBuffers(device, physicalDevice, maxVertices) ||
      !CreatePipeline(device, renderPass)) {
    Shutdown(device);
    return false;
  }
  return true;
}

void DebugRenderer::Shutdown(VkDevice device) {
  if (m_Pipeline != VK_NULL_HANDLE)
    vkDestroyPipeline(device, m_Pipeline, nullptr);
  if (m_Layout != VK_NULL_HANDLE)
    vkDestroyPipelineLayout(device, m_Layout, nullptr);
  for (auto &frame : m_Frames) {
    frame.vertices.Shutdown(device);
    frame.uniform.Shutdown(device);
    frame.descriptor = VK_NULL_HANDLE;
  }
  if (m_DescriptorPool != VK_NULL_HANDLE)
    vkDestroyDescriptorPool(device, m_DescriptorPool, nullptr);
  if (m_DescriptorLayout != VK_NULL_HANDLE)
    vkDestroyDescriptorSetLayout(device, m_DescriptorLayout, nullptr);
  m_Pipeline = VK_NULL_HANDLE;
  m_Layout = VK_NULL_HANDLE;
  m_DescriptorPool = VK_NULL_HANDLE;
  m_DescriptorLayout = VK_NULL_HANDLE;
  m_Vertices.clear();
}

// ══════════════════════════════════════
//  Primitivas
// ══════════════════════════════════════

void DebugRenderer::AddLine(const Math::Vec3 &from, const Math::Vec3 &to,
                            const Math::Vec3 &color) {
  m_Vertices.push_back({from, color});
  m_Vertices.push_back({to, color});
}

void DebugRenderer::AddBox(const Math::Vec3 &center, const Math::Vec3 &half,
                           const Math::Vec3 &color) {
  Math::Vec3 v[8] = {
      center + Math::Vec3(-half.x, -half.y, -half.z),
      center + Math::Vec3(half.x, -half.y, -half.z),
      center + Math::Vec3(half.x, half.y, -half.z),
      center + Math::Vec3(-half.x, half.y, -half.z),
      center + Math::Vec3(-half.x, -half.y, half.z),
      center + Math::Vec3(half.x, -half.y, half.z),
      center + Math::Vec3(half.x, half.y, half.z),
      center + Math::Vec3(-half.x, half.y, half.z),
  };
  // 12 aristas
  int edges[][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6},
                    {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
  for (auto &e : edges)
    AddLine(v[e[0]], v[e[1]], color);
}

void DebugRenderer::AddRay(const Math::Vec3 &origin,
                           const Math::Vec3 &direction, float length,
                           const Math::Vec3 &color) {
  Math::Vec3 end = origin + glm::normalize(direction) * length;
  AddLine(origin, end, color);
}

void DebugRenderer::AddSphere(const Math::Vec3 &center, float radius,
                              const Math::Vec3 &color, int segments) {
  float step = Math::TWO_PI / static_cast<float>(segments);
  // 3 círculos (XY, XZ, YZ)
  for (int i = 0; i < segments; i++) {
    float a0 = step * i, a1 = step * (i + 1);
    float c0 = std::cos(a0) * radius, s0 = std::sin(a0) * radius;
    float c1 = std::cos(a1) * radius, s1 = std::sin(a1) * radius;
    AddLine(center + Math::Vec3(c0, s0, 0), center + Math::Vec3(c1, s1, 0),
            color);
    AddLine(center + Math::Vec3(c0, 0, s0), center + Math::Vec3(c1, 0, s1),
            color);
    AddLine(center + Math::Vec3(0, c0, s0), center + Math::Vec3(0, c1, s1),
            color);
  }
}

void DebugRenderer::AddCapsule(const Math::Vec3 &a, const Math::Vec3 &b,
                               float radius, const Math::Vec3 &color,
                               int segments) {
  // Línea central
  AddLine(a, b, color);
  // Esferas en los extremos
  AddSphere(a, radius, color, segments);
  AddSphere(b, radius, color, segments);
}

void DebugRenderer::AddGrid(float size, int divisions,
                            const Math::Vec3 &color) {
  float half = size * 0.5f;
  float step = size / static_cast<float>(divisions);
  for (int i = 0; i <= divisions; i++) {
    float pos = -half + step * i;
    AddLine(Math::Vec3(pos, 0, -half), Math::Vec3(pos, 0, half), color);
    AddLine(Math::Vec3(-half, 0, pos), Math::Vec3(half, 0, pos), color);
  }
}

void DebugRenderer::AddAxis(const Math::Vec3 &origin, float scale) {
  AddLine(origin, origin + Math::Vec3(scale, 0, 0), Math::Vec3(1, 0, 0));
  AddLine(origin, origin + Math::Vec3(0, scale, 0), Math::Vec3(0, 1, 0));
  AddLine(origin, origin + Math::Vec3(0, 0, scale), Math::Vec3(0, 0, 1));
}

// ══════════════════════════════════════
//  Flush
// ══════════════════════════════════════

void DebugRenderer::Flush(VkCommandBuffer cmd, VkDevice device,
                          const Math::Mat4 &viewProjection, uint32_t frameIndex) {
  if (frameIndex >= m_Frames.size()) {
    m_Vertices.clear();
    return;
  }
  auto &frame = m_Frames[frameIndex];
  if (m_Vertices.empty())
    return;

  uint32_t vertexCount = static_cast<uint32_t>(m_Vertices.size());
  VkDeviceSize dataSize = sizeof(DebugVertex) * vertexCount;

  if (dataSize > m_VertexBufferSize) {
    // Buffer demasiado pequeño — truncar
    vertexCount =
        static_cast<uint32_t>(m_VertexBufferSize / sizeof(DebugVertex));
    dataSize = m_VertexBufferSize;
  }

  // BeginFrame must have completed this slot's fence before either upload.
  DebugUBO ubo;
  ubo.viewProjection = viewProjection;
  if (!frame.vertices.Upload(device, m_Vertices.data(), dataSize) ||
      !frame.uniform.Upload(device, &ubo, sizeof(ubo))) {
    m_Vertices.clear();
    return;
  }

  // Bind y dibujar
  vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
  vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Layout, 0, 1,
                          &frame.descriptor, 0, nullptr);

  VkBuffer buffers[] = {frame.vertices.GetHandle()};
  VkDeviceSize offsets[] = {0};
  vkCmdBindVertexBuffers(cmd, 0, 1, buffers, offsets);

  vkCmdDraw(cmd, vertexCount, 1, 0, 0);

  m_Vertices.clear();
}

// ══════════════════════════════════════
//  Pipeline (LINE_LIST)
// ══════════════════════════════════════

bool DebugRenderer::CreatePipeline(VkDevice device, VkRenderPass renderPass) {
  VulkanShader vertShader, fragShader;
  if (!vertShader.LoadFromFile(device, "shaders/debug.vert.spv"))
    return false;
  if (!fragShader.LoadFromFile(device, "shaders/debug.frag.spv")) {
    vertShader.Shutdown(device);
    return false;
  }

  std::array<VkPipelineShaderStageCreateInfo, 2> stages{};
  stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
  stages[0].module = vertShader.GetModule();
  stages[0].pName = "main";
  stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
  stages[1].module = fragShader.GetModule();
  stages[1].pName = "main";

  // Vertex input: DebugVertex (pos + color)
  VkVertexInputBindingDescription binding{};
  binding.binding = 0;
  binding.stride = sizeof(DebugVertex);
  binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

  std::array<VkVertexInputAttributeDescription, 2> attrs{};
  attrs[0] = {0, 0, VK_FORMAT_R32G32B32_SFLOAT,
              offsetof(DebugVertex, position)};
  attrs[1] = {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(DebugVertex, color)};

  VkPipelineVertexInputStateCreateInfo vertexInput{};
  vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
  vertexInput.vertexBindingDescriptionCount = 1;
  vertexInput.pVertexBindingDescriptions = &binding;
  vertexInput.vertexAttributeDescriptionCount =
      static_cast<uint32_t>(attrs.size());
  vertexInput.pVertexAttributeDescriptions = attrs.data();

  // LINE_LIST
  VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
  inputAssembly.sType =
      VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
  inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST;

  VkPipelineViewportStateCreateInfo viewportState{};
  viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
  viewportState.viewportCount = 1;
  viewportState.scissorCount = 1;

  VkPipelineRasterizationStateCreateInfo rasterizer{};
  rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
  rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
  rasterizer.lineWidth = 1.0f;
  rasterizer.cullMode = VK_CULL_MODE_NONE;

  VkPipelineMultisampleStateCreateInfo multisampling{};
  multisampling.sType =
      VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
  multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

  VkPipelineColorBlendAttachmentState blendAttachment{};
  blendAttachment.colorWriteMask =
      VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
      VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
  blendAttachment.blendEnable = VK_FALSE;

  VkPipelineColorBlendStateCreateInfo blending{};
  blending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
  blending.attachmentCount = 1;
  blending.pAttachments = &blendAttachment;

  std::array<VkDynamicState, 2> dynStates = {VK_DYNAMIC_STATE_VIEWPORT,
                                             VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo dynState{};
  dynState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
  dynState.dynamicStateCount = static_cast<uint32_t>(dynStates.size());
  dynState.pDynamicStates = dynStates.data();

  // Layout con descriptor
  VkPipelineLayoutCreateInfo layoutInfo{};
  layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
  layoutInfo.setLayoutCount = 1;
  layoutInfo.pSetLayouts = &m_DescriptorLayout;

  if (vkCreatePipelineLayout(device, &layoutInfo, nullptr, &m_Layout) != VK_SUCCESS) {
    vertShader.Shutdown(device);
    fragShader.Shutdown(device);
    return false;
  }

  VkPipelineDepthStencilStateCreateInfo depth{};
  depth.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
  depth.depthTestEnable = VK_FALSE;
  depth.depthWriteEnable = VK_FALSE;

  VkGraphicsPipelineCreateInfo pipeInfo{};
  pipeInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
  pipeInfo.stageCount = static_cast<uint32_t>(stages.size());
  pipeInfo.pStages = stages.data();
  pipeInfo.pVertexInputState = &vertexInput;
  pipeInfo.pInputAssemblyState = &inputAssembly;
  pipeInfo.pViewportState = &viewportState;
  pipeInfo.pRasterizationState = &rasterizer;
  pipeInfo.pMultisampleState = &multisampling;
  pipeInfo.pDepthStencilState = &depth;
  pipeInfo.pColorBlendState = &blending;
  pipeInfo.pDynamicState = &dynState;
  pipeInfo.layout = m_Layout;
  pipeInfo.renderPass = renderPass;

  VkResult result = vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1,
                                              &pipeInfo, nullptr, &m_Pipeline);

  vertShader.Shutdown(device);
  fragShader.Shutdown(device);

  if (result != VK_SUCCESS) {
    std::cerr << "[DebugRenderer] Error al crear pipeline\n";
    return false;
  }

  std::cout << "[DebugRenderer] Pipeline creado\n";
  return true;
}

// ══════════════════════════════════════
//  Buffers
// ══════════════════════════════════════

bool DebugRenderer::CreateBuffers(VkDevice device,
                                  VkPhysicalDevice physicalDevice,
                                  uint32_t maxVertices) {
  m_VertexBufferSize = sizeof(DebugVertex) * static_cast<VkDeviceSize>(maxVertices);
  for (auto &frame : m_Frames)
    if (!frame.vertices.Init(device, physicalDevice, m_VertexBufferSize,
                            VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))
      return false;
  return true;
}

bool DebugRenderer::CreateDescriptors(VkDevice device,
                                      VkPhysicalDevice physicalDevice) {
  VkDescriptorSetLayoutBinding binding{};
  binding.binding = 0;
  binding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  binding.descriptorCount = 1;
  binding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
  VkDescriptorSetLayoutCreateInfo layout{};
  layout.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
  layout.bindingCount = 1;
  layout.pBindings = &binding;
  if (vkCreateDescriptorSetLayout(device, &layout, nullptr, &m_DescriptorLayout) != VK_SUCCESS)
    return false;

  VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, MAX_FRAMES_IN_FLIGHT};
  VkDescriptorPoolCreateInfo pool{};
  pool.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
  pool.poolSizeCount = 1;
  pool.pPoolSizes = &size;
  pool.maxSets = MAX_FRAMES_IN_FLIGHT;
  if (vkCreateDescriptorPool(device, &pool, nullptr, &m_DescriptorPool) != VK_SUCCESS)
    return false;

  for (auto &frame : m_Frames) {
    if (!frame.uniform.Init(device, physicalDevice, sizeof(DebugUBO),
                            VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))
      return false;
    VkDescriptorSetAllocateInfo allocation{};
    allocation.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocation.descriptorPool = m_DescriptorPool;
    allocation.descriptorSetCount = 1;
    allocation.pSetLayouts = &m_DescriptorLayout;
    if (vkAllocateDescriptorSets(device, &allocation, &frame.descriptor) != VK_SUCCESS)
      return false;
    VkDescriptorBufferInfo buffer{frame.uniform.GetHandle(), 0, sizeof(DebugUBO)};
    VkWriteDescriptorSet write{};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = frame.descriptor;
    write.dstBinding = 0;
    write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    write.descriptorCount = 1;
    write.pBufferInfo = &buffer;
    vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
  }
  return true;
}

} // namespace Zoldrix::Renderer

#include <array>
#include <iostream>
#include <zoldrix/renderer/vertex.h>
#include <zoldrix/renderer/vk_pipeline.h>
#include <zoldrix/renderer/vk_shader.h>

namespace Zoldrix::Renderer {
bool VulkanPipeline::Init(VkDevice device, const PipelineConfig &config) {
  // ── Cargar shaders ──
  VulkanShader vertShader, fragShader;
  if (!vertShader.LoadFromFile(device, config.vertShaderPath)) {
    std::cerr << "[VulkanPipeline] Error cargando vertex shader\n";
    return false;
  }
  if (!fragShader.LoadFromFile(device, config.fragShaderPath)) {
    std::cerr << "[VulkanPipeline] Error cargando fragment shader\n";
    vertShader.Shutdown(device);
    return false;
  }

  // ── Shader stages ──
  VkPipelineShaderStageCreateInfo vertStage{};
  vertStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  vertStage.stage = VK_SHADER_STAGE_VERTEX_BIT;
  vertStage.module = vertShader.GetModule();
  vertStage.pName = "main";

  VkPipelineShaderStageCreateInfo fragStage{};
  fragStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  fragStage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
  fragStage.module = fragShader.GetModule();
  fragStage.pName = "main";

  std::array<VkPipelineShaderStageCreateInfo, 2> shaderStages = {vertStage,
                                                                 fragStage};

  // ── Vertex input ──
  auto bindingDesc = Vertex::GetBindingDescription();
  auto attrDescs = Vertex::GetAttributeDescriptions();

  VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
  vertexInputInfo.sType =
      VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

  if (config.useVertexInput) {
    vertexInputInfo.vertexBindingDescriptionCount = 1;
    vertexInputInfo.pVertexBindingDescriptions = &bindingDesc;
    vertexInputInfo.vertexAttributeDescriptionCount =
        static_cast<uint32_t>(attrDescs.size());
    vertexInputInfo.pVertexAttributeDescriptions = attrDescs.data();
  } else {
    vertexInputInfo.vertexBindingDescriptionCount = 0;
    vertexInputInfo.vertexAttributeDescriptionCount = 0;
  }

  // ── Input assembly ──
  VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
  inputAssembly.sType =
      VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
  inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  inputAssembly.primitiveRestartEnable = VK_FALSE;

  // ── Viewport y scissor (dinámicos) ──
  VkPipelineViewportStateCreateInfo viewportState{};
  viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
  viewportState.viewportCount = 1;
  viewportState.scissorCount = 1;

  // ── Rasterizer ──
  VkPipelineRasterizationStateCreateInfo rasterizer{};
  rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
  rasterizer.depthClampEnable = VK_FALSE;
  rasterizer.rasterizerDiscardEnable = VK_FALSE;
  rasterizer.polygonMode = config.polygonMode;
  rasterizer.lineWidth = 1.0f;
  rasterizer.cullMode = config.cullMode;
  rasterizer.frontFace = config.frontFace;
  rasterizer.depthBiasEnable = VK_FALSE;

  // ── Multisampling ──
  VkPipelineMultisampleStateCreateInfo multisampling{};
  multisampling.sType =
      VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
  multisampling.sampleShadingEnable = VK_FALSE;
  multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
  // ── Depth stencil ──
  VkPipelineDepthStencilStateCreateInfo depthStencil{};
  depthStencil.sType =
      VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
  depthStencil.depthTestEnable = config.depthTest ? VK_TRUE : VK_FALSE;
  depthStencil.depthWriteEnable = config.depthTest && config.depthWrite ? VK_TRUE : VK_FALSE;
  depthStencil.depthCompareOp = config.depthCompare;
  depthStencil.depthBoundsTestEnable = VK_FALSE;
  depthStencil.stencilTestEnable = VK_FALSE;

  // ── Color blending ──
  VkPipelineColorBlendAttachmentState colorBlendAttachment{};
  colorBlendAttachment.colorWriteMask =
      VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
      VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
  colorBlendAttachment.blendEnable = VK_FALSE;

  VkPipelineColorBlendStateCreateInfo colorBlending{};
  colorBlending.sType =
      VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
  colorBlending.logicOpEnable = VK_FALSE;
  colorBlending.attachmentCount = 1;
  colorBlending.pAttachments = &colorBlendAttachment;

  // ── Dynamic state (viewport + scissor) ──
  std::array<VkDynamicState, 2> dynamicStates = {VK_DYNAMIC_STATE_VIEWPORT,
                                                 VK_DYNAMIC_STATE_SCISSOR};

  VkPipelineDynamicStateCreateInfo dynamicState{};
  dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
  dynamicState.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
  dynamicState.pDynamicStates = dynamicStates.data();

  // ── Pipeline layout ──
  VkPushConstantRange pushRange{};
  pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
  pushRange.offset = 0;
  pushRange.size = config.pushConstantSize;

  VkPipelineLayoutCreateInfo layoutInfo{};
  layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;

  if (config.descriptorLayout != VK_NULL_HANDLE) {
    layoutInfo.setLayoutCount = 1;
    layoutInfo.pSetLayouts = &config.descriptorLayout;
  }

  if (config.pushConstantSize > 0) {
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges = &pushRange;
  }

  VkResult result =
      vkCreatePipelineLayout(device, &layoutInfo, nullptr, &m_Layout);
  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanPipeline] Error al crear pipeline layout\n";
    vertShader.Shutdown(device);
    fragShader.Shutdown(device);
    return false;
  }

  // ── Graphics pipeline ──
  VkGraphicsPipelineCreateInfo pipelineInfo{};
  pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
  pipelineInfo.stageCount = static_cast<uint32_t>(shaderStages.size());
  pipelineInfo.pStages = shaderStages.data();
  pipelineInfo.pVertexInputState = &vertexInputInfo;
  pipelineInfo.pInputAssemblyState = &inputAssembly;
  pipelineInfo.pViewportState = &viewportState;
  pipelineInfo.pRasterizationState = &rasterizer;
  pipelineInfo.pMultisampleState = &multisampling;
  pipelineInfo.pColorBlendState = &colorBlending;
  pipelineInfo.pDepthStencilState = &depthStencil;
  pipelineInfo.pDynamicState = &dynamicState;
  pipelineInfo.layout = m_Layout;
  pipelineInfo.renderPass = config.renderPass;
  pipelineInfo.subpass = 0;

  result = vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipelineInfo,
                                     nullptr, &m_Pipeline);

  // Limpiar shader modules (ya no se necesitan)
  vertShader.Shutdown(device);
  fragShader.Shutdown(device);

  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanPipeline] Error al crear graphics pipeline\n";
    return false;
  }

  std::cout << "[VulkanPipeline] Pipeline gráfico creado\n";
  return true;
}

void VulkanPipeline::Shutdown(VkDevice device) {
  if (m_Pipeline != VK_NULL_HANDLE) {
    vkDestroyPipeline(device, m_Pipeline, nullptr);
    m_Pipeline = VK_NULL_HANDLE;
  }
  if (m_Layout != VK_NULL_HANDLE) {
    vkDestroyPipelineLayout(device, m_Layout, nullptr);
    m_Layout = VK_NULL_HANDLE;
  }
}

} // namespace Zoldrix::Renderer

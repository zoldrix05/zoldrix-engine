#include "game_renderer.h"
#include "hud_font.h"
#include <zoldrix/math/math.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <stdexcept>
namespace RobotGame {
using namespace Math;
using namespace Renderer;
namespace {
struct CameraData { Mat4 view, projection; };
struct ObjectData { Mat4 model; Vec4 tint; };
constexpr VkDeviceSize HudCapacity = sizeof(Vertex) * 120000;
void Require(bool ok, const char *message) { if (!ok) throw std::runtime_error(message); }
Mat4 At(Vec3 position) { return glm::translate(Mat4(1), position); }
}
GameRenderer::~GameRenderer() { Shutdown(); }
void GameRenderer::Init(Core::Window &window, const std::string &resourceDirectory) {
  const std::filesystem::path resources(resourceDirectory);
  m_Window = &window; m_Shutdown = false;
  VkContextConfig context; context.appName = "Robot - version 2.0";
  Require(m_Context.Init(window.GetHandle(), context), "No se pudo iniciar Vulkan");
  const auto device = m_Context.GetDevice().GetLogicalDevice();
  const auto physical = m_Context.GetDevice().GetPhysicalDevice();
  m_Extent = m_Context.GetSwapchain().GetExtent();
  Require(m_Pass.Init(device, m_Context.GetSwapchain().GetFormat()), "Render pass");
  Require(m_Framebuffers.Init(device, physical, m_Pass.GetHandle(),
      m_Context.GetSwapchain().GetImageViews(), m_Extent), "Framebuffers");
  Require(m_Descriptors.Init(device, MAX_FRAMES_IN_FLIGHT), "Descriptores");
  for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
    Require(m_Cameras[i].Init(device, physical, sizeof(CameraData), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT), "Buffer de camara");
    m_Descriptors.UpdateUniformBuffer(device, i, m_Cameras[i].GetHandle(), sizeof(CameraData));
    Require(m_HudBuffers[i].Init(device, physical, HudCapacity, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT), "Buffer de interfaz");
  }
  PipelineConfig config;
  config.renderPass = m_Pass.GetHandle(); config.extent = m_Extent;
  config.vertShaderPath = (resources / "shaders/world.vert.spv").string();
  config.fragShaderPath = (resources / "shaders/world.frag.spv").string();
  config.useVertexInput = true; config.cullMode = VK_CULL_MODE_NONE;
  config.descriptorLayout = m_Descriptors.GetLayout(); config.pushConstantSize = sizeof(ObjectData);
  Require(m_WorldPipeline.Init(device, config), "Pipeline del escenario");
  config.vertShaderPath = (resources / "shaders/hud.vert.spv").string();
  config.fragShaderPath = (resources / "shaders/hud.frag.spv").string();
  config.depthTest = false; config.descriptorLayout = VK_NULL_HANDLE; config.pushConstantSize = 0;
  Require(m_HudPipeline.Init(device, config), "Pipeline de interfaz");
  const auto family = m_Context.GetDevice().GetQueueFamilies().graphicsFamily.value();
  Require(m_Commands.Init(device, family), "Comandos Vulkan");
  VkCommandPoolCreateInfo pool{}; pool.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  pool.queueFamilyIndex = family;
  Require(vkCreateCommandPool(device, &pool, nullptr, &m_UploadPool) == VK_SUCCESS, "Pool de recursos");
  std::vector<Vertex> vertices;
  std::vector<uint32_t> indices;
  const Vec3 corners[] = {{-.5f,-.5f,-.5f},{.5f,-.5f,-.5f},{.5f,.5f,-.5f},{-.5f,.5f,-.5f},
                           {-.5f,-.5f,.5f},{.5f,-.5f,.5f},{.5f,.5f,.5f},{-.5f,.5f,.5f}};
  const int faces[][4] = {{0,3,2,1},{4,5,6,7},{0,4,7,3},{1,2,6,5},{3,7,6,2},{0,1,5,4}};
  const Vec3 normals[] = {{0,0,-1},{0,0,1},{-1,0,0},{1,0,0},{0,1,0},{0,-1,0}};
  for (int face = 0; face < 6; ++face) {
    uint32_t base = vertices.size();
    for (int v = 0; v < 4; ++v) vertices.push_back({corners[faces[face][v]], Vec3(1), normals[face], Vec2(0)});
    for (uint32_t index : {0u,1u,2u,0u,2u,3u}) indices.push_back(base + index);
  }
  Require(m_Cube.Init(device, physical, m_UploadPool, m_Context.GetDevice().GetGraphicsQueue(), vertices, indices), "Malla base");
}
void GameRenderer::Shutdown() {
  if (m_Shutdown) return;
  m_Shutdown = true;
  const auto device = m_Context.GetDevice().GetLogicalDevice();
  if (device) {
    vkDeviceWaitIdle(device);
    m_Cube.Shutdown(device);
    if (m_UploadPool) vkDestroyCommandPool(device, m_UploadPool, nullptr);
    m_UploadPool = VK_NULL_HANDLE;
    for (auto &buffer : m_Cameras) buffer.Shutdown(device);
    for (auto &buffer : m_HudBuffers) buffer.Shutdown(device);
    m_Commands.Shutdown(device); m_WorldPipeline.Shutdown(device); m_HudPipeline.Shutdown(device);
    m_Descriptors.Shutdown(device); m_Framebuffers.Shutdown(device); m_Pass.Shutdown(device);
  }
  m_Context.Shutdown();
}
void GameRenderer::Resize() {
  const auto device = m_Context.GetDevice().GetLogicalDevice();
  vkDeviceWaitIdle(device); m_Framebuffers.Shutdown(device);
  m_Context.OnResize(m_Window->GetWidth(), m_Window->GetHeight());
  m_Extent = m_Context.GetSwapchain().GetExtent();
  Require(m_Framebuffers.Init(device, m_Context.GetDevice().GetPhysicalDevice(), m_Pass.GetHandle(),
      m_Context.GetSwapchain().GetImageViews(), m_Extent), "Cambio de tamano");
  m_Window->ResetResizedFlag(); m_Commands.ResetResize();
}
void GameRenderer::Box(VkCommandBuffer cmd, const Mat4 &transform, Vec3 size, Vec3 color, float glow) {
  ObjectData object{glm::scale(transform, size), Vec4(color, glow)};
  vkCmdPushConstants(cmd, m_WorldPipeline.GetLayout(), VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(object), &object);
  m_Cube.Draw(cmd);
}
void GameRenderer::Box(VkCommandBuffer cmd, Vec3 center, Vec3 size, Vec3 color, float glow) {
  Box(cmd, At(center), size, color, glow);
}
void GameRenderer::Robot(VkCommandBuffer cmd, GameSession &game, float time) {
  const Vec3 p = game.RenderPlayer();
  Mat4 root = At(p) * glm::rotate(Mat4(1), game.Facing(), UP);
  const Vec3 dark(.10f,.17f,.19f), shell(.26f,.65f,.62f), cream(.87f,.85f,.72f), glow(.30f,.94f,.92f);
  const float walk = std::sin(game.WalkCycle()) * .65f * game.WalkBlend();
  Box(cmd, p + Vec3(0,.012f,0), {.8f,.015f,.65f}, {.10f,.17f,.18f});
  Box(cmd, root * At({0,.83f,0}), {.55f,.52f,.37f}, shell);
  Box(cmd, root * At({0,.51f,0}), {.43f,.14f,.32f}, dark);
  Box(cmd, root * At({0,1.22f,0}), {.58f,.40f,.49f}, cream);
  Box(cmd, root * At({0,1.23f,-.255f}), {.46f,.19f,.035f}, dark);
  for (float side : {-1.f,1.f}) {
    Box(cmd, root * At({side*.13f,1.23f,-.28f}), {.08f,.08f,.035f}, glow, 1);
    // Each foot spends half a stride on the ground. Its backwards travel
    // matches the robot's forward distance instead of a sliding sine swing.
    const float phase = std::fmod(game.WalkCycle() + (side > 0 ? PI : 0.f), TWO_PI);
    const bool stance = phase < PI;
    const float t = stance ? phase / PI : (phase - PI) / PI;
    const float footZ = (stance ? -.24f + .48f * t : .24f * std::cos(PI * t)) * game.WalkBlend();
    const float footY = .09f + (stance ? 0.f : .13f * std::sin(PI * t)) * game.WalkBlend();
    const float legDrop = .49f - (footY + .05f);
    const float legLength = std::sqrt(legDrop * legDrop + footZ * footZ);
    const Mat4 leg = root * At({side*.16f, (.49f + footY + .05f)*.5f, footZ*.5f}) *
        glm::rotate(Mat4(1), std::atan2(-footZ, legDrop), Vec3(1,0,0));
    Box(cmd, leg, {.19f,legLength,.22f}, cream);
    Box(cmd, root * At({side*.16f,footY,footZ-.06f}), {.24f,.14f,.36f}, dark);
    Mat4 arm = root * At({side*.37f,1.01f,0}) * glm::rotate(Mat4(1), (game.HoldingCrate() ? 1.2f : -side*walk), Vec3(1,0,0));
    Box(cmd, arm * At({0,-.18f,0}), {.16f,.40f,.18f}, shell);
    Box(cmd, arm * At({0,-.40f,0}), {.18f,.14f,.20f}, dark);
  }
  Box(cmd, root * At({0,.86f,.26f}), {.38f,.42f,.18f}, dark);
  Box(cmd, root * At({0,.86f,.36f}), {.20f,.25f,.04f}, glow, .7f);
  Box(cmd, root * At({.19f,1.50f,.04f}), {.035f,.18f,.035f}, dark);
  Box(cmd, root * At({.19f,1.61f,.04f}), {.08f,.08f,.08f}, {.95f,.65f,.24f}, .8f);
}
void GameRenderer::Render(GameSession &game, Vec3 eye, Vec3 target, float time,
                          bool paused, bool started, bool captured) {
  if (m_Window->WasResized() || m_Commands.NeedsResize()) Resize();
  const auto device = m_Context.GetDevice().GetLogicalDevice();
  uint32_t image;
  const auto cmd = m_Commands.BeginFrame(device, m_Context.GetSwapchain().GetHandle(), image);
  if (!cmd) return;
  const uint32_t frame = m_Commands.GetCurrentFrame();
  CameraData camera;
  camera.view = glm::lookAt(eye, target, UP);
  camera.projection = glm::perspectiveRH_ZO(Radians(58), float(m_Extent.width)/m_Extent.height, .08f, 90.f);
  camera.projection[1][1] *= -1;
  Require(m_Cameras[frame].Upload(device, &camera, sizeof(camera)), "Actualizar camara");
  std::array<VkClearValue,2> clear{};
  clear[0].color = {{.075f,.12f,.14f,1}}; clear[1].depthStencil = {1,0};
  VkRenderPassBeginInfo begin{}; begin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
  begin.renderPass = m_Pass.GetHandle(); begin.framebuffer = m_Framebuffers[image];
  begin.renderArea.extent = m_Extent; begin.clearValueCount = clear.size(); begin.pClearValues = clear.data();
  vkCmdBeginRenderPass(cmd, &begin, VK_SUBPASS_CONTENTS_INLINE);
  VkViewport viewport{0,0,float(m_Extent.width),float(m_Extent.height),0,1};
  VkRect2D scissor{{0,0},m_Extent};
  vkCmdSetViewport(cmd,0,1,&viewport); vkCmdSetScissor(cmd,0,1,&scissor);
  vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_WorldPipeline.GetHandle());
  auto descriptor = m_Descriptors.GetSet(frame);
  vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,m_WorldPipeline.GetLayout(),0,1,&descriptor,0,nullptr);
  m_Cube.Bind(cmd);
  for (const auto &block : game.Blocks())
    Box(cmd, At(block.center) * glm::toMat4(block.rotation), block.size, block.color);
  // Floor joints and a lit route towards the exit.
  for (int i = -22; i <= 16; i += 2) Box(cmd, {0,.006f,float(i)}, {20,.01f,.025f}, {.18f,.26f,.28f});
  for (float x : {-8.f,-4.f,0.f,4.f,8.f}) Box(cmd, {x,.007f,-3}, {.025f,.01f,38}, {.18f,.26f,.28f});
  for (int z = 5; z > -12; z -= 2) Box(cmd, {.8f,.022f,float(z)}, {.12f,.018f,.6f}, {.34f,.72f,.69f}, .5f);
  for (const auto &crate : game.Crates()) {
    const auto model = game.World().GetRenderTransform(crate.body);
    Box(cmd, model, crate.size, crate.color);
    Box(cmd, model * At({0,.25f,-.505f}), {.85f,.10f,.02f}, {.88f,.66f,.32f});
    Box(cmd, model * At({0,0,-.51f}), {.08f,.85f,.02f}, {.25f,.24f,.19f});
  }
  // The plate has a visible cable and a latched green relay signal.
  const Vec3 relayColor = game.RelayPowered() ? Vec3(.3f,.95f,.56f) : Vec3(.98f,.65f,.22f);
  Box(cmd,game.PlatePosition()+Vec3(0,.025f,0),{2.15f,.045f,2.15f},
      game.PlateOccupied() ? Vec3(.3f,.8f,.5f) : Vec3(.65f,.47f,.18f),.25f);
  for(float x : {-3.8f,-3.f,-2.2f})
    Box(cmd,{x,.13f,4.5f},{.08f,.012f,1.8f},relayColor,.7f);
  Box(cmd,{-3,.02f,2.9f},{.06f,.02f,1.2f},relayColor,.6f);
  Box(cmd,{-1.5f,.02f,2.35f},{3,.02f,.06f},relayColor,.6f);
  const float warehouseY=1.5f+game.WarehouseDoorProgress()*3.2f;
  Box(cmd,{0,warehouseY,2},{2.95f,3,.48f},{.24f,.30f,.37f});
  for(float x : {-1.f,0.f,1.f}) Box(cmd,{x,warehouseY,2.26f},{.14f,2.6f,.03f},relayColor,.3f);
  Box(cmd,{0,3.6f,2.4f},{2.5f,.12f,.08f},relayColor,1);
  // Checkpoint and electrical hazard are deliberately outside the required route.
  Box(cmd,{0,.018f,0},{2.4f,.025f,1.4f},game.CheckpointActive()?Vec3(.25f,.8f,.62f):Vec3(.3f,.42f,.44f),.4f);
  const Vec3 hazard = game.HazardPosition();
  Box(cmd,hazard,{3.6f,.035f,3.6f},{.18f,.22f,.25f});
  for(int i=0;i<7;++i)
    Box(cmd,hazard+Vec3(-1.5f+i*.5f,.03f,0),{.13f,.025f,3.3f},{1.f,.39f,.1f},.7f);
  for(float side : {-1.f,1.f}) {
    Box(cmd,hazard+Vec3(side*1.85f,.48f,0),{.15f,.95f,.15f},{.27f,.32f,.36f});
    Box(cmd,hazard+Vec3(side*1.85f,1.f,0),{.22f,.14f,.22f},{1.f,.4f,.15f},1);
  }
  // Terminal, sliding gate, and small solar-powered garden behind it.
  const Vec3 terminal = game.SocketPosition();
  Box(cmd, terminal + Vec3(0,.27f,0), {.95f,.13f,.78f}, {.66f,.70f,.65f});
  const Vec3 signal = game.Battery() == BatteryState::Installed ? Vec3(.36f,.94f,.62f) : Vec3(.97f,.58f,.22f);
  Box(cmd, terminal + Vec3(0,.10f,.37f), {.52f,.18f,.03f}, signal, 1);
  const float gateY = 1.5f + game.DoorProgress() * 3.2f;
  Box(cmd, {0,gateY,-12}, {2.95f,3,.48f}, {.23f,.35f,.36f});
  for (float x : {-1.f,0.f,1.f}) Box(cmd, {x,gateY,-11.74f}, {.15f,2.6f,.035f}, {.78f,.55f,.25f});
  Box(cmd, {0,3.6f,-11.55f}, {2.5f,.12f,.08f}, signal, .9f);
  const Vec3 battery = game.BatteryPosition();
  Mat4 batteryModel = At(battery);
  if (game.Battery() == BatteryState::OnPlatform)
    batteryModel *= glm::rotate(Mat4(1), time*.5f, UP);
  Box(cmd, batteryModel, {.36f,.64f,.30f}, {.23f,.30f,.30f});
  Box(cmd, batteryModel * At({0,0,-.16f}), {.25f,.43f,.03f}, {.98f,.69f,.24f}, .9f);
  Box(cmd, batteryModel * At({0,.36f,0}), {.16f,.10f,.16f}, {.85f,.87f,.70f});
  if (game.Battery() == BatteryState::OnPlatform) {
    const float bob = std::sin(time*2)*.12f;
    Box(cmd, {-5,3.1f+bob,-9}, {.14f,.14f,.14f}, {.98f,.72f,.30f}, 1);
  }
  Box(cmd, {0,.025f,-16}, {3.5f,.035f,2.5f}, {.21f,.51f,.42f}, .2f);
  for (float x : {-6.f,6.f}) {
    Box(cmd, {x,.3f,-15.5f}, {2.4f,.6f,2.4f}, {.35f,.40f,.34f});
    Box(cmd, {x,.62f,-15.5f}, {2.1f,.05f,2.1f}, {.17f,.24f,.16f});
    for (float side : {-.6f,.6f}) {
      Box(cmd, {x+side,1.0f,-15.5f}, {.13f,.7f,.13f}, {.30f,.35f,.18f});
      Box(cmd, {x+side,1.35f,-15.5f}, {.75f,.6f,.7f}, {.34f,.56f,.34f});
    }
  }
  Robot(cmd, game, time);
  Hud(game,paused,started,captured);
  Require(m_HudVertices.size()*sizeof(Vertex) <= HudCapacity, "Interfaz demasiado grande");
  Require(m_HudBuffers[frame].Upload(device,m_HudVertices.data(),m_HudVertices.size()*sizeof(Vertex)), "Actualizar interfaz");
  vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,m_HudPipeline.GetHandle());
  VkBuffer hudBuffer=m_HudBuffers[frame].GetHandle(); VkDeviceSize offset=0;
  vkCmdBindVertexBuffers(cmd,0,1,&hudBuffer,&offset);
  vkCmdDraw(cmd,m_HudVertices.size(),1,0,0);
  vkCmdEndRenderPass(cmd);
  m_Commands.EndFrame(device,m_Context.GetSwapchain().GetHandle(),m_Context.GetDevice().GetGraphicsQueue(),
                       m_Context.GetDevice().GetPresentQueue(),image);
}
void GameRenderer::Rect(float x,float y,float width,float height,Vec3 color) {
  // HUD coordinates use a virtual 1280x720 canvas fitted into the window.
  const float scale=std::min(float(m_Extent.width)/1280,float(m_Extent.height)/720);
  const float ox=(m_Extent.width-1280*scale)*.5f, oy=(m_Extent.height-720*scale)*.5f;
  const float left=2*(ox+x*scale)/m_Extent.width-1, right=2*(ox+(x+width)*scale)/m_Extent.width-1;
  const float top=2*(oy+y*scale)/m_Extent.height-1, bottom=2*(oy+(y+height)*scale)/m_Extent.height-1;
  for (Vec3 p : {Vec3(left,top,0),Vec3(right,top,0),Vec3(right,bottom,0),
                Vec3(left,top,0),Vec3(right,bottom,0),Vec3(left,bottom,0)})
    m_HudVertices.push_back({p,color,Vec3(0,0,1),Vec2(0)});
}
void GameRenderer::Text(float x,float y,const std::string &text,float scale,Vec3 color) {
  for (char c : text) {
    auto glyph=Glyph(c);
    for (int row=0;row<7;++row) for(int col=0;col<5;++col)
      if (glyph[row] & (1 << (4-col))) Rect(x+col*scale,y+row*scale,scale,scale,color);
    x+=6*scale;
  }
}
void GameRenderer::Hud(GameSession &game,bool paused,bool started,bool captured) {
  m_HudVertices.clear();
  const Vec3 panel(.055f,.09f,.11f), white(.87f,.91f,.86f), teal(.35f,.86f,.79f), muted(.54f,.66f,.65f), orange(.98f,.69f,.32f);
  Rect(24,24,1232,64,panel); Rect(24,24,4,64,teal);
  Text(45,40,"ROBOT / V2.0",3,white);
  Text(470,41,game.Objective(),2,teal);
  Rect(24,625,1232,70,panel);
  Text(44,644,"WASD MOVER   RATON CAMARA   ESPACIO SALTAR   SHIFT CORRER",2,white);
  Text(44,670,"F CAJA   E BATERIA   R REINICIAR   ESC PAUSA   TAB CURSOR",2,muted);
  Text(1010,670,captured ? "CAMARA ACTIVA" : "CURSOR LIBRE",2,teal);
  Text(44,596,game.HoldingCrate() ? "CAJA SUJETA / F PARA SOLTAR" : "ALMACEN - CAJAS SOBRE PLACAS",2,teal);
  Text(740,596,game.CheckpointActive() ? "PUNTO DE CONTROL ACTIVO" : "PUNTO DE CONTROL PENDIENTE",2,muted);
  auto prompt=game.Prompt();
  if (!prompt.empty() && !paused && !game.Completed()) {
    const float width=prompt.size()*12+40;
    Rect(640-width*.5f,548,width,45,panel); Text(660-width*.5f,563,prompt,2,orange);
  }
  if (game.Battery()==BatteryState::Carried && !paused) Text(45,108,"BATERIA RECUPERADA",2,orange);
  if (paused || !started || game.Completed()) {
    Rect(285,150,710,405,panel); Rect(285,150,710,5,teal);
    if (game.Completed()) {
      Text(330,195,"SISTEMA RESTAURADO",4,teal);
      Text(330,265,"UNA PUERTA ABIERTA. EL PRIMER PASO.",2,white);
      Text(330,310,"RECORRIDO 2.0 COMPLETADO",3,white);
      Text(330,385,"R - VOLVER A JUGAR",3,orange);
      Text(330,445,"ESC - PAUSA    CERRAR VENTANA - SALIR",2,muted);
    } else if (!started) {
      Text(330,190,"ROBOT",7,white); Text(590,225,"VERSION 2.0",2,teal);
      Text(330,280,"RESTAURA LA INSTALACION",3,teal);
      Text(330,329,"F: CAJAS A LA PLACA. E: BATERIA.",2,white);
      Text(330,360,"ACTIVA EL RELE Y ENCUENTRA LA SALIDA.",2,white);
      Text(330,420,"ENTER - COMENZAR",3,orange);
      Text(330,490,"CERRAR VENTANA - SALIR",2,muted);
    } else {
      Text(330,200,"PAUSA",5,white);
      Text(330,290,"ESC / ENTER - CONTINUAR",3,teal);
      Text(330,350,"R - REINICIAR RECORRIDO",3,orange);
      Text(330,430,"CERRAR VENTANA - SALIR",2,muted);
    }
  } else {
    Rect(635,355,10,2,white); Rect(639,351,2,10,white);
  }
}
}

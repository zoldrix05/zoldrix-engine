#include <zoldrix/core/window.h>

#include <GLFW/glfw3.h>
#include <iostream>

namespace Zoldrix::Core {
Window::~Window() { Shutdown(); }

bool Window::Init(const WindowConfig &config) {
  if (!glfwInit()) {
    std::cerr << "[Window] Error: No se pudo inicializar GLFW\n";
    return false;
  }

  // No crear contexto OpenGL — usaremos Vulkan
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, config.resizable ? GLFW_TRUE : GLFW_FALSE);

  m_Window = glfwCreateWindow(config.width, config.height, config.title.c_str(),
                              nullptr, nullptr);
  if (!m_Window) {
    std::cerr << "[Window] Error: No se pudo crear la ventana\n";
    glfwTerminate();
    return false;
  }

  m_Width = config.width;
  m_Height = config.height;

  // Guardar puntero a esta instancia para los callbacks
  glfwSetWindowUserPointer(m_Window, this);
  glfwSetFramebufferSizeCallback(m_Window, FramebufferResizeCallback);

  std::cout << "[Window] Creada: " << config.title << " (" << m_Width << "x"
            << m_Height << ")\n";
  return true;
}

void Window::Shutdown() {
  if (m_Window) {
    glfwDestroyWindow(m_Window);
    m_Window = nullptr;
    glfwTerminate();
  }
}

bool Window::ShouldClose() const {
  return m_Window ? glfwWindowShouldClose(m_Window) : true;
}

void Window::PollEvents() { glfwPollEvents(); }

void Window::WaitEvents() { glfwWaitEvents(); }

void Window::WaitEventsTimeout(double timeout) { glfwWaitEventsTimeout(timeout); }

void Window::FramebufferResizeCallback(GLFWwindow *window, int width,
                                       int height) {
  auto *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
  if (self) {
    self->m_Width = width;
    self->m_Height = height;
    self->m_Resized = true;

    if (self->m_ResizeCallback)
      self->m_ResizeCallback(width, height);
  }
}

} // namespace Zoldrix::Core

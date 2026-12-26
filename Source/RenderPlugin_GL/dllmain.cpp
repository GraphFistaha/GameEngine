#include <PluginInterfaces/OpenGLContext.hpp>

#include <GameFramework.hpp>

#include "OpenGL.h"
#include "ScreenDevice.hpp"

namespace
{
class GLPlugin final : public GameFramework::RenderPlugin,
                       public GameFramework::IOpenGLContextRequirements
{
public:
  GameFramework::OpenGLContextRequirements GetOpenGLContextRequirements() const noexcept override
  {
    return {};
  }

  GameFramework::ScreenDeviceUPtr CreateScreenDevice(GameFramework::IWindow & window) override
  {
    auto * context = dynamic_cast<GameFramework::IOpenGLContext *>(&window);
    if (!context || !RenderPluginGL::InitializeContext(*context))
    {
      GameFramework::Log(GameFramework::LogMessageType::Error,
                         "Cannot initialize OpenGL core profile for window ", window.GetId());
      return {};
    }
    return std::make_unique<RenderPluginGL::ScreenDevice>(window, *context);
  }

  void PreloadResources() override {}
  void Tick() override {}
};
} // namespace

PLUGIN_API std::unique_ptr<GameFramework::IPluginInstance> CreateInstance(
  const GameFramework::IPluginLoader &)
{
  return std::make_unique<GLPlugin>();
}

#include <PluginInterfaces/OpenGLContext.hpp>

#include <GameFramework.hpp>

#include "ScreenDevice.hpp"

namespace
{
class GLPlugin final : public GameFramework::RenderPlugin,
                       public GameFramework::IOpenGLContextRequirements
{
public:
  GameFramework::OpenGLContextRequirements GetOpenGLContextRequirements() const noexcept override
  {
    return {4, 3, 24};
  }

  GameFramework::ScreenDeviceUPtr CreateScreenDevice(GameFramework::IWindow & window) override
  {
    auto * context = dynamic_cast<GameFramework::IOpenGLContext *>(&window);
    if (!context)
    {
      GameFramework::Log(GameFramework::LogMessageType::Error,
                         "Cannot initialize OpenGL core profile for window ", window.GetId());
      return {};
    }
    auto gl = std::make_unique<RenderPluginGL::OpenGL>(*context);
    if (!gl->SupportsIndirectDrawing())
    {
      return {};
    }
    return std::make_unique<RenderPluginGL::ScreenDevice>(window, *context, std::move(gl));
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

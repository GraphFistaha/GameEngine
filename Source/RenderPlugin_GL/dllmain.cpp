#include <PluginInterfaces/OpenGLContext.hpp>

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
    return std::make_unique<RenderPluginGL::ScreenDevice>(window);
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

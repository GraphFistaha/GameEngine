#include <PluginInterfaces/OpenGLContext.hpp>

#include <Assets/TextureAssetCache.hpp>

#include "ScreenDevice.hpp"

namespace
{
class GLPlugin final : public GameFramework::RenderPlugin,
                       public GameFramework::IOpenGLContextRequirements
{
public:
  /// @brief Registers the decoded texture cache before any screen devices are created.
  GLPlugin()
  {
    auto & caches = GameFramework::GetAssetCacheRegistry();
    if (!caches.Get<Assets::TextureAssetCache>())
    {
      caches.ConstructCache<Assets::TextureAssetCache>();
      m_ownsTextureCache = true;
    }
  }

  /// @brief Waits for owned texture loads after the renderer's devices are destroyed.
  ~GLPlugin() override
  {
    if (m_ownsTextureCache)
      GameFramework::GetAssetCacheRegistry().DestroyCache<Assets::TextureAssetCache>();
  }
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

private:
  bool m_ownsTextureCache = false;
};
} // namespace

PLUGIN_API std::unique_ptr<GameFramework::IPluginInstance> CreateInstance(
  const GameFramework::IPluginLoader &)
{
  return std::make_unique<GLPlugin>();
}

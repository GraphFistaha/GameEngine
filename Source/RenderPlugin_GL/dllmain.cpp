#include <Assets/TextureAssetCache.hpp>
#include <PluginInterfaces/OpenGLContext.hpp>
#include <RenderPlugin_GL/ScreenDevice.hpp>

namespace
{
class GLPlugin final : public GameFramework::RenderPlugin,
                       public GameFramework::IOpenGLContextRequirements
{
public:
  /// @brief Registers the decoded texture cache before any screen devices are created.
  GLPlugin();

  /// @brief Waits for owned texture loads after the renderer's devices are destroyed.
  virtual ~GLPlugin() override;

  /// @brief Requests the OpenGL profile used by screen devices.
  virtual GameFramework::OpenGLContextRequirements GetOpenGLContextRequirements()
    const noexcept override;

  /// @brief Creates a screen device for the owning window.
  virtual GameFramework::ScreenDeviceUPtr CreateScreenDevice(
    GameFramework::IWindow & window) override;

  /// @brief Leaves loading to the scene and asset cache.
  virtual void PreloadResources() override;
  /// @brief Leaves frame work to the screen devices.
  virtual void Tick() override;

private:
  bool m_ownsTextureCache = false;
};

GLPlugin::GLPlugin()
{
  auto & caches = GameFramework::GetAssetCacheRegistry();
  if (!caches.Get<Assets::TextureAssetCache>())
  {
    caches.ConstructCache<Assets::TextureAssetCache>();
    m_ownsTextureCache = true;
  }
}

GLPlugin::~GLPlugin()
{
  if (m_ownsTextureCache)
    GameFramework::GetAssetCacheRegistry().DestroyCache<Assets::TextureAssetCache>();
}

GameFramework::OpenGLContextRequirements GLPlugin::GetOpenGLContextRequirements() const noexcept
{
  return {};
}

GameFramework::ScreenDeviceUPtr GLPlugin::CreateScreenDevice(GameFramework::IWindow & window)
{
  return std::make_unique<RenderPluginGL::ScreenDevice>(window);
}

void GLPlugin::PreloadResources()
{
}

void GLPlugin::Tick()
{
}
} // namespace

PLUGIN_API std::unique_ptr<GameFramework::IPluginInstance> CreateInstance(
  const GameFramework::IPluginLoader &)
{
  return std::make_unique<GLPlugin>();
}

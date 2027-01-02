#include <filesystem>

#include <Assets/AssetsRegistry.hpp>
#include <GameFramework.hpp>
#include <PluginInterfaces/OpenGLContext.hpp>

#include "ScreenDevice.hpp"

namespace
{
/// Owns the built-in shader catalog for the lifetime of the renderer.
class GLPlugin final : public GameFramework::RenderPlugin,
                       public GameFramework::IOpenGLContextRequirements
{
public:
  /// Register built-ins before any window creates its pipelines.
  GLPlugin()
  {
    const std::filesystem::path shaderDatabase = std::filesystem::absolute("./RenderPluginGLData");
    if (std::filesystem::is_regular_file(shaderDatabase / GameFramework::s_assetsModuleFilename))
    {
      m_shaderDatabase = shaderDatabase;
      GameFramework::GetAssetsRegistry().LoadDatabase(m_shaderDatabase);
    }
    else
    {
      GameFramework::Log(GameFramework::LogMessageType::Error, "Missing OpenGL shader database in ",
                         shaderDatabase);
    }
  }

  /// Release the catalog after devices have been destroyed.
  virtual ~GLPlugin() override
  {
    if (!m_shaderDatabase.empty())
    {
      try
      {
        GameFramework::GetAssetsRegistry().DeleteDatabase(m_shaderDatabase);
      }
      catch (const std::filesystem::filesystem_error & error)
      {
        // The registry canonicalizes the directory again, even if it disappeared at runtime.
        GameFramework::Log(GameFramework::LogMessageType::Error, error.what());
      }
    }
  }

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

private:
  std::filesystem::path m_shaderDatabase;
};
} // namespace

PLUGIN_API std::unique_ptr<GameFramework::IPluginInstance> CreateInstance(
  const GameFramework::IPluginLoader &)
{
  return std::make_unique<GLPlugin>();
}

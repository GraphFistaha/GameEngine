//=========================================
/// \file    dllmain.cpp
/// \brief   Renders a cube material sample with a movable camera.
//=========================================
#include <cmath>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include <FPSCamera.hpp>
#include <GameFramework.hpp>

using namespace GameFramework;

/// Identifies the input bindings used by the sample.
enum ActionCode
{
  Quit,
  MoveForward,
  MoveBackward,
  MoveLeft,
  MoveRight,
  RotateCamera
};

/// Displays cubes using solid and textured materials and the default pipeline.
class Hello3D : public GameFramework::GamePlugin
{
  float t = 0.0;
  FPSCamera m_camera{Vec3f{0.0, -1.0, 0.0}};
  GameFramework::Uuid mat1;
  GameFramework::Uuid mat2;
  GameFramework::Uuid m_tiles;

public:
  /// Loads the game data from the plugin directory.
  Hello3D(const std::filesystem::path & path);
  /// Releases the game state.
  virtual ~Hello3D() override = default;

  /// Returns the sample name.
  virtual std::string GetGameName() const override;
  /// Returns the camera and quit bindings.
  virtual std::vector<InputBinding> GetInputConfiguration() const override;

  /// Updates the animation time.
  virtual void Tick(double deltaTime) override;

  /// Submits one frame to the device.
  virtual void Render(GameFramework::IDevice & device) override;

  /// Returns the initial window configuration.
  virtual std::vector<ProtoWindow> GetOutputConfiguration() const override;

private:
  /// Handles quit events.
  virtual void OnAction(const EventAction & action) override;
  /// Handles camera movement.
  virtual void OnAction(const ContinousAction & action) override;
  /// Handles camera rotation.
  virtual void OnAction(const AxisAction & action) override;

private:
  std::vector<InputQueue *> m_listenedInput;
  std::vector<SignalsQueue *> m_boundSignalsQueue;
};

//--------------------------------------------
//
// Loads the material database and positions the camera.
//
//--------------------------------------------
Hello3D::Hello3D(const std::filesystem::path & path)
{
  m_camera.SetPosition(Vec3f{0, 0, 10});

  GetAssetsRegistry().LoadDatabase(path / "Hello3D_Data");
  const Asset red = GetAssetsRegistry().GetAsset("Materials/Cube1.mat");
  const Asset blue = GetAssetsRegistry().GetAsset("Materials/Cube2.mat");
  const Asset tiles = GetAssetsRegistry().GetAsset("Materials/Tiles.mat");
  if (tiles && tiles.GetType() == AssetTypes::Material)
  {
    m_tiles = tiles.GetUUID();
  }
  if (red && red.GetType() == AssetTypes::Material)
  {
    mat1 = red.GetUUID();
  }
  if (blue && blue.GetType() == AssetTypes::Material)
  {
    mat2 = blue.GetUUID();
  }
}

//--------------------------------------------
//
// Supplies the name shown by the launcher.
//
//--------------------------------------------
std::string Hello3D::GetGameName() const
{
  return "Hello3D";
}

//--------------------------------------------
//
// Binds movement, rotation and quit actions.
//
//--------------------------------------------
std::vector<InputBinding> Hello3D::GetInputConfiguration() const
{
  // clang-format off
  std::vector<InputBinding>
    actions{{"Quit", ActionCode::Quit, "KeyEscape", ActionType::Event},
            {"MoveForward", ActionCode::MoveForward, "KeyW", ActionType::Continous},
            {"MoveBackward", ActionCode::MoveBackward, "KeyS", ActionType::Continous},
            {"MoveLeft", ActionCode::MoveLeft, "KeyA",  ActionType::Continous},
            {"MoveRight", ActionCode::MoveRight, "KeyD",  ActionType::Continous},
            {"RotateCamera", ActionCode::RotateCamera, "MouseCursorX+MouseCursorY;GamepadLeftStickX+GamepadLeftStickY", ActionType::Axis}};
  // clang-format on
  return actions;
}

//--------------------------------------------
//
// Requests a single game window.
//
//--------------------------------------------
std::vector<ProtoWindow> Hello3D::GetOutputConfiguration() const
{
  std::vector<ProtoWindow> windows{{1, "Hello3D", 800, 600}};
  return windows;
}

//--------------------------------------------
//
// Requests shutdown on the quit action.
//
//--------------------------------------------
void Hello3D::OnAction(const EventAction & action)
{
  if (action.code == ActionCode::Quit)
  {
    GenerateSignal(GameSignal::Quit);
  }
}

//--------------------------------------------
//
// Moves the camera for held keys.
//
//--------------------------------------------
void Hello3D::OnAction(const ContinousAction & action)
{
  if (action.code == ActionCode::MoveForward)
  {
    m_camera.MoveCamera(m_camera.GetFrontVector());
  }
  if (action.code == ActionCode::MoveBackward)
  {
    m_camera.MoveCamera(-m_camera.GetFrontVector());
  }
  if (action.code == ActionCode::MoveLeft)
  {
    m_camera.MoveCamera(m_camera.GetRightVector());
  }
  if (action.code == ActionCode::MoveRight)
  {
    m_camera.MoveCamera(-m_camera.GetRightVector());
  }
}

//--------------------------------------------
//
// Rotates the camera from mouse or joystick input.
//
//--------------------------------------------
void Hello3D::OnAction(const AxisAction & axis)
{
  if (axis.code == ActionCode::RotateCamera)
  {
    if (axis.device == InputDevice::MOUSE)
    {
      m_camera.RotateCamera({-axis.deltaValue[0], -axis.deltaValue[1]});
    }
    if (!!(axis.device & InputDevice::ANY_JOYSTICK))
    {
      m_camera.RotateCamera({-axis.axisValue[0], -axis.axisValue[1]});
    }
  }
}

//--------------------------------------------
//
// Advances the animation and invalidates the render cache.
//
//--------------------------------------------
void Hello3D::Tick(double deltaTime)
{
  t += static_cast<float>(deltaTime);
  GenerateSignal(GameSignal::InvalidateRenderCache);
  GameFramework::Log(GameFramework::LogMessageType::Info, "Tick: ", deltaTime * 1000.0,
                     " FPS: ", 1.0 / deltaTime);
}

//--------------------------------------------
//
// Submits the background and the material sample cubes.
//
//--------------------------------------------
void Hello3D::Render(GameFramework::IDevice & device)
{
  if (auto scene = device.AcquireScene2D())
  {
    scene->SetBackground({0.2f, 0.5f, (std::sin(t * 0.5f) + 1.0f) / 2.0f});
  }
  if (auto scene = device.AcquireScene3D())
  {
    Render::Camera cam;
    cam.SetPlacement(m_camera.GetPosition(), m_camera.GetFrontVector());
    cam.SetPerspectiveSettings(
      Render::PerspectiveSettings{45.0f, device.GetAspectRatio(), {0.1f, 100.0f}});
    scene->SetCamera(cam);
    // Interleave materials so the renderer can group opaque cubes by program.
    scene->AddCube(Render::Cube(Vec3f{-3, 2, 0}, mat1));
    scene->AddCube(Render::Cube(Vec3f{0, 2, 0}, mat2));
    scene->AddCube(Render::Cube(Vec3f{3, 2, 0}, mat1));
    scene->AddCube(Render::Cube());
    scene->AddCube(Render::Cube(Vec3f{-2, 0, 0}, m_tiles));
    scene->AddCube(Render::Cube(Vec3f{-3, -2, 0}, mat2));
    scene->AddCube(Render::Cube(Vec3f{0, -2, 0}, mat1));
    scene->AddCube(Render::Cube(Vec3f{3, -2, 0}, mat2));
  }
}

//--------------------------------------------
//
// Creates the game using the plugin directory.
//
//--------------------------------------------
PLUGIN_API std::unique_ptr<GameFramework::IPluginInstance> CreateInstance(
  const GameFramework::IPluginLoader & loader)
{
  return std::make_unique<Hello3D>(loader.Path());
}

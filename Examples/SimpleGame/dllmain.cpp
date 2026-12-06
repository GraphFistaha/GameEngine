#include <iostream>
#include <cmath>
#include <memory>
#include <vector>

#include <GameFramework.hpp>
using namespace GameFramework;

enum Windows
{
  TEST_WINDOW1,
  TEST_WINDOW2
};

enum ActionCode
{
  Quit,
  MoveForward,
  MoveBackward,
  MoveLeft,
  MoveRight,
};

class SimpleGame : public GameFramework::GamePlugin
{
  float t = 0.0;

public:
  SimpleGame() = default;
  virtual ~SimpleGame() override = default;

  virtual std::string GetGameName() const override { return "SimpleGame"; }
  virtual std::vector<InputBinding> GetInputConfiguration() const override;

  ///
  virtual void Tick(double deltaTime) override;

  /// Loop over game object and choose the way to render it
  virtual void Render(GameFramework::IDevice & device) override;

  virtual std::vector<ProtoWindow> GetOutputConfiguration() const override;

private:
  virtual void OnAction(const EventAction & action) override;

private:
  std::vector<InputQueue *> m_listenedInput;
  std::vector<SignalsQueue *> m_boundSignalsQueue;
};

std::vector<InputBinding> SimpleGame::GetInputConfiguration() const
{
  // clang-format off
  std::vector<InputBinding> actions{
    {"Quit", ActionCode::Quit, "KeyEscape", ActionType::Event},
    {"MoveForward", ActionCode::MoveForward, "KeyW", ActionType::Continous},
    {"MoveBackward", ActionCode::MoveBackward, "KeyS", ActionType::Continous},
    {"MoveLeft", ActionCode::MoveLeft, "KeyA", ActionType::Continous},
    {"MoveRight", ActionCode::MoveRight, "KeyD", ActionType::Continous},
  };
  // clang-format on
  return actions;
}

std::vector<ProtoWindow> SimpleGame::GetOutputConfiguration() const
{
  std::vector<ProtoWindow> windows{{TEST_WINDOW1, "SimpleGame", 800, 600},
                                   {TEST_WINDOW2, "TestWindow", 500, 500}};
  return windows;
}

void SimpleGame::OnAction(const EventAction & evt)
{
  if (evt.code == ActionCode::Quit)
    GenerateSignal(GameSignal::Quit);
}

void SimpleGame::Tick(double deltaTime)
{
  t += static_cast<float>(deltaTime);
  GenerateSignal(GameSignal::InvalidateRenderCache);
  GameFramework::Log(GameFramework::LogMessageType::Info, "Tick: ", deltaTime * 1000.0,
                     " FPS: ", 1.0 / deltaTime);
}

void SimpleGame::Render(GameFramework::IDevice & device)
{
  auto scene = device.AcquireScene2D();
  if (scene)
  {
    if (device.GetOwnerId() == TEST_WINDOW1)
    {
      scene->SetBackground({0.2f, 0.5f, (std::sin(t * 0.5f) + 1.0f) / 2.0f});
      float width = 0.5f + (std::sin(t) + 1.0f) / 2.0f;
      float height = 0.5f + (std::sin(t) + 1.0f) / 2.0f;
      scene->AddRect({-0.5f, -0.5f, width, height});
    }
    else
    {
      scene->SetBackground({0.2f, 0.5f, 0.7f});
      scene->AddRect(Render::Rect2d{-0.3f, -0.3f, 0.6f, 0.6f});
    }
  }
}

/// creates global game instance
PLUGIN_API std::unique_ptr<GameFramework::IPluginInstance> CreateInstance(
  const GameFramework::IPluginLoader & loader)
{
  return std::make_unique<SimpleGame>();
}

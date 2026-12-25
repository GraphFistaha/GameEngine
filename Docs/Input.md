# Input from GLFW to game actions

Each window provides an `InputBackend`. The launcher gives that backend to a framework `InputController`. Controllers for all outputs publish to the same launcher-owned `InputQueue`, which the game listens to. [Launcher](../Source/Launcher/main.cpp) · [InputBackend.hpp](../Source/GameFramework/Input/InputBackend.hpp)

## From a key press to a game callback

This trace follows an Escape press in `Hello3D` after the launcher has installed the game's `KeyEscape` binding. [Hello3D source](../Examples/Hello3D/dllmain.cpp)

```mermaid
sequenceDiagram
    participant L as Launcher
    participant W as GLFW window and backend
    participant C as InputController
    participant B as ButtonProcessor
    participant Q as InputQueue
    participant G as Game plugin
    L->>W: PollEvents() through window plugin
    W->>W: OnKeyAction() records the Escape press
    L->>C: GenerateInputEvents()
    C->>B: TickAction(currentTime)
    B->>W: CheckButtonState(KEYBOARD, KEY_ESCAPE)
    W-->>B: JUST_PRESSED
    C->>B: GetAction()
    B-->>C: EventAction with Quit code
    C->>Q: PushEvent() through InputProducer
    L->>G: ProcessInput()
    G->>Q: PopEvent() through InputConsumer
    Q-->>G: GameInputEvent containing EventAction
    G->>G: OnAction(const EventAction&)
```

The window callback saves device state. The action is produced later, when the controller samples that state and the button processor finds a match. Mouse button and cursor callbacks update the same backend, and the GLFW instance samples connected gamepads during polling. [GlfwWindow.cpp](../Source/GlfwWindowPlugin/GlfwWindow.cpp) · [GlfwInstance.cpp](../Source/GlfwWindowPlugin/GlfwInstance.cpp) · [InputController.cpp](../Source/GameFramework/Input/InputController.cpp) · [ButtonProcessor.cpp](../Source/GameFramework/Input/ButtonProcessor.cpp)

`ProcessInput()` drains the queue and visits each event variant to choose an `OnAction()` overload. In this example, the game responds by generating `GameSignal::Quit`, which the launcher handles after the render phase. [InputQueue.cpp](../Source/GameFramework/Input/InputQueue.cpp) · [GamePlugin.cpp](../Source/GameFramework/PluginInterfaces/GamePlugin.cpp) · [Launcher](../Source/Launcher/main.cpp)

## Bindings and action types

Each `InputBinding` has a name, a game-defined integer code, a binding expression, and an action type. The parser groups alternatives by device. A semicolon separates alternatives, `+` groups buttons of a chord or components of an axis value, and `&` adds a modifier to a button such as `KeyA&Ctrl`. Use the names in the binding parser when adding a binding. [Input.hpp](../Source/GameFramework/Input/Input.hpp) · [BindingParser.cpp](../Source/GameFramework/Input/BindingParser.cpp)

| Type | Processor behavior |
| --- | --- |
| `ActionType::Event` | Produces an `EventAction` when the button condition activates. |
| `ActionType::Continous` | Produces a `ContinousAction` while the button condition evaluates as active, with its start time and duration. `Continous` is the current API spelling. |
| `ActionType::Axis` | Produces an `AxisAction` with current values and deltas from sampled axes. |

The button processor compares the full sampled `PressState` with the state produced by the parser. That parser starts with `JUST_PRESSED`, and the GLFW backend reports `PRESSING` on key repeat. When tracing a movement binding, check the exact sampled state as well as the action type. [Button processor](../Source/GameFramework/Input/ButtonProcessor.cpp) · [GLFW state conversion](../Source/GlfwWindowPlugin/GlfwInput.cpp)

In `Hello3D`, the `RotateCamera` binding groups `MouseCursorX+MouseCursorY` as one alternative and `GamepadLeftStickX+GamepadLeftStickY` as another. The axis processor samples the components through the backend. The game's axis callback applies mouse deltas or the current stick values to the camera. [AxisProcessor.cpp](../Source/GameFramework/Input/AxisProcessor.cpp) · [Hello3D source](../Examples/Hello3D/dllmain.cpp)

## Update bindings at runtime

Return the updated bindings from `GetInputConfiguration()` and generate `GameSignal::UpdateInputConfiguration`. During signal processing, the launcher fetches the bindings and passes them to each controller's `SetInputBindings()`. Controllers rebuild their parsed bindings and processors for connected devices. A newly connected device gets processors for its matching bindings, and disconnecting removes them. The updated processors take effect in the next input phase. [Launcher](../Source/Launcher/main.cpp) · [InputController.cpp](../Source/GameFramework/Input/InputController.cpp)

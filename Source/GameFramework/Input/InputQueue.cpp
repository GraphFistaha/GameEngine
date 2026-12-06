#include "InputQueue.hpp"

#include <new>
#include <vector>

#include <concurrentqueue.h>
#include <Input/Input.hpp>

namespace GameFramework
{


struct InputQueue::Queue final
{
  moodycamel::ConcurrentQueue<GameInputEvent> impl;
};

InputQueue::InputQueue()
  : m_queue(new InputQueue::Queue())
{
}

InputQueue::~InputQueue()
{
  delete m_queue;
}

void InputQueue::PushEvent(const GameInputEvent & event)
{
  if (!m_queue->impl.enqueue(event))
    throw std::bad_alloc();
}

std::optional<GameInputEvent> InputQueue::PopEvent()
{
  GameInputEvent result;
  return m_queue->impl.try_dequeue(result) ? std::make_optional(result) : std::nullopt;
}

struct details::InputsQueueList final
{
  std::vector<InputQueue *> impl;
};

InputProducer::InputProducer()
  : m_boundInputs(new details::InputsQueueList)
{
}

InputProducer::~InputProducer()
{
  delete m_boundInputs;
}

void InputProducer::BindInputQueue(InputQueue & queue)
{
  m_boundInputs->impl.push_back(&queue);
}

void InputProducer::PushInputEvent(const GameInputEvent & event)
{
  for (auto * queue : m_boundInputs->impl)
    queue->PushEvent(event);
}

InputConsumer::InputConsumer()
  : m_listenedInputs(new details::InputsQueueList)
{
}

InputConsumer::~InputConsumer()
{
  delete m_listenedInputs;
}

std::optional<GameInputEvent> InputConsumer::ConsumeInputEvent()
{
  // î÷åíü ñïîðíî
  for (auto * queue : m_listenedInputs->impl)
  {
    auto evt = queue->PopEvent();
    if (evt.has_value())
      return evt;
  }
  return std::nullopt;
}

void InputConsumer::ListenInputQueue(GameFramework::InputQueue & queue)
{
  m_listenedInputs->impl.push_back(&queue);
};

} // namespace GameFramework

//=========================================
/// \file TestWindow.hpp
/// \brief Shared factory for tests that exercise an actual renderer context.
//=========================================
#pragma once

#include <PluginInterfaces/OpenGLContext.hpp>

namespace RenderPluginGL::Tests
{
/// Creates a test window. The caller must keep the window plugin loaded.
GameFramework::WindowUPtr CreateTestWindow(GameFramework::IPluginLoader & loader, int id = 1);
} // namespace RenderPluginGL::Tests

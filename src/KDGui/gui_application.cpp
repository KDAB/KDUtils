/*
  This file is part of KDUtils.

  SPDX-FileCopyrightText: 2018 Klarälvdalens Datakonsult AB, a KDAB Group company <info@kdab.com>
  Author: Paul Lemire <paul.lemire@kdab.com>

  SPDX-License-Identifier: MIT

  Contact KDAB at <info@kdab.com> for commercial licensing options.
*/

#include "gui_application.h"
#if defined(PLATFORM_LINUX)
#if defined(PLATFORM_XCB)
#include <KDGui/platform/linux/xcb/linux_xcb_platform_integration.h>
#endif
#if defined(PLATFORM_WAYLAND)
#include <KDGui/platform/linux/wayland/linux_wayland_platform_integration.h>
#endif
#elif defined(PLATFORM_WIN32)
#include <KDGui/platform/win32/win32_gui_platform_integration.h>
#elif defined(PLATFORM_MACOS)
#include <KDGui/platform/cocoa/cocoa_platform_integration.h>
#elif defined(ANDROID)
#include <KDGui/platform/android/android_platform_integration.h>
#endif

#include <KDUtils/logging.h>

using namespace KDGui;

namespace {
#if defined(PLATFORM_LINUX)
std::unique_ptr<KDGui::AbstractGuiPlatformIntegration> createLinuxIntegration()
{
    bool prefersXcb = false;

    // TODO(doc): document this behavior
    if (const char *preferredPlatform = std::getenv("KDGUI_PLATFORM")) { // NOLINT(concurrency-mt-unsafe)
        prefersXcb = std::string_view{ preferredPlatform } == "xcb"; // NOLINT(clang-analyzer-deadcode.DeadStores)
    }

#if defined(PLATFORM_WAYLAND) && defined(PLATFORM_XCB)
    if (LinuxWaylandPlatformIntegration::checkAvailable() && !prefersXcb)
        return std::make_unique<LinuxWaylandPlatformIntegration>();
    else
        return std::make_unique<LinuxXcbPlatformIntegration>();
#elif defined(PLATFORM_WAYLAND)
    (void)prefersXcb;
    return std::make_unique<LinuxWaylandPlatformIntegration>();
#elif defined(PLATFORM_XCB)
    (void)prefersXcb;
    return std::make_unique<LinuxXcbPlatformIntegration>();
#else
#error "KDGui on Linux needs XCB or Wayland"
#endif
}
#endif
} // namespace

GuiApplication::GuiApplicationConstructionParams GuiApplication::createPlatformIntegration(std::unique_ptr<AbstractGuiPlatformIntegration> integration)
{
    if (!integration) {
#if defined(ANDROID)
        integration = std::make_unique<AndroidPlatformIntegration>();
#elif defined(PLATFORM_LINUX)
        integration = createLinuxIntegration();
#elif defined(PLATFORM_WIN32)
        integration = std::make_unique<Win32GuiPlatformIntegration>();
#elif defined(PLATFORM_MACOS)
        integration = std::make_unique<CocoaPlatformIntegration>();
#else
        static_assert(false, "No valid platform integration could be found.");
#endif
    }
    auto eventLoop = integration->createGuiEventLoop();

    return GuiApplication::GuiApplicationConstructionParams{
        std::move(integration),
        std::move(eventLoop)
    };
}

GuiApplication::GuiApplication(GuiApplication::GuiApplicationConstructionParams params)
    : CoreApplication(std::move(params.platformIntegration), std::move(params.platformEventLoop))
{
}

GuiApplication::GuiApplication(std::unique_ptr<AbstractGuiPlatformIntegration> platformIntegration)
    : GuiApplication(createPlatformIntegration(std::move(platformIntegration)))
{
}

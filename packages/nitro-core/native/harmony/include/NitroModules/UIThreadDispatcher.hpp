#pragma once

#include <NitroModules/Dispatcher.hpp>

namespace margelo::nitro {

/**
 * Runs functions on the ArkTS main thread bound by `harmony::initializeUIThread`.
 */
class UIThreadDispatcher : public Dispatcher {
public:
  void runSync(std::function<void()>&& function) override;
  void runAsync(std::function<void()>&& function) override;
  bool isOnDispatcher() override;
};

} // namespace margelo::nitro

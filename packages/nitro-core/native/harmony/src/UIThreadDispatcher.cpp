#include <NitroModules/NitroHarmony.hpp>
#include <NitroModules/UIThreadDispatcher.hpp>
#include <atomic>
#include <future>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>

namespace margelo::nitro {

namespace {

  // Written by initializeUIThread before `isInitialized` is published; the thread never changes afterwards.
  std::thread::id uiThreadId;
  napi_env uiThreadEnv = nullptr; // guarded by initializeMutex
  std::atomic<napi_threadsafe_function> uiThreadFunction{nullptr};
  std::atomic<bool> isInitialized{false};
  std::mutex initializeMutex;

  // Runs on the ArkTS main thread. An exception escaping a task terminates the
  // process, as an uncaught exception on the UI thread does on other platforms.
  void callTask(napi_env env, napi_value, void*, void* data) noexcept {
    std::unique_ptr<std::function<void()>> task(static_cast<std::function<void()>*>(data));
    if (env == nullptr) {
      // The env is being torn down: drop the task without running it.
      return;
    }
    (*task)();
  }

  void throwIfNotInitialized() {
    if (!isInitialized.load(std::memory_order_acquire)) [[unlikely]] {
      throw std::runtime_error("Nitro's UI thread is not set up. Call margelo::nitro::harmony::initializeUIThread(env) "
                               "on the ArkTS main thread first.");
    }
  }

} // namespace

void harmony::initializeUIThread(napi_env env) {
  std::lock_guard lock(initializeMutex);
  if (isInitialized.load(std::memory_order_acquire)) {
    if (uiThreadId != std::this_thread::get_id()) {
      throw std::runtime_error("Nitro's UI thread is already bound to another thread.");
    }
    if (uiThreadEnv == env) {
      return;
    }
    // A new env on the same thread (e.g. a recreated ability): post to it from now on.
  }
  napi_value name;
  if (napi_create_string_utf8(env, "NitroUIThreadDispatcher", NAPI_AUTO_LENGTH, &name) != napi_ok) {
    throw std::runtime_error("Failed to create the name of Nitro's UI thread function.");
  }
  napi_threadsafe_function function = nullptr;
  napi_status status = napi_create_threadsafe_function(env, nullptr, nullptr, name, 0, 1, nullptr, nullptr, nullptr, callTask, &function);
  if (status != napi_ok) {
    throw std::runtime_error("Failed to create Nitro's UI thread function (napi_status " + std::to_string(status) + ").");
  }
  // Pending UI work must not keep the ArkTS event loop alive on its own.
  napi_unref_threadsafe_function(env, function);
  uiThreadId = std::this_thread::get_id();
  uiThreadEnv = env;
  uiThreadFunction.store(function, std::memory_order_release);
  isInitialized.store(true, std::memory_order_release);
}

void UIThreadDispatcher::runAsync(std::function<void()>&& function) {
  throwIfNotInitialized();
  auto task = std::make_unique<std::function<void()>>(std::move(function));
  // Tail insertion keeps Nitro's UI tasks in the order they were posted.
  napi_threadsafe_function threadsafeFunction = uiThreadFunction.load(std::memory_order_acquire);
  napi_status status = napi_call_threadsafe_function_with_priority(threadsafeFunction, task.get(), napi_priority_high, true);
  if (status != napi_ok) [[unlikely]] {
    throw std::runtime_error("Failed to post a task to the UI thread (napi_status " + std::to_string(status) + ").");
  }
  task.release();
}

bool UIThreadDispatcher::isOnDispatcher() {
  // Before initializeUIThread no thread is the UI thread, as for a runtime without a dispatcher on other platforms.
  return isInitialized.load(std::memory_order_acquire) && std::this_thread::get_id() == uiThreadId;
}

void UIThreadDispatcher::runSync(std::function<void()>&& function) {
  if (isOnDispatcher()) {
    function();
    return;
  }
  auto completion = std::make_shared<std::promise<void>>();
  auto future = completion->get_future();
  runAsync([function = std::move(function), completion] {
    try {
      function();
      completion->set_value();
    } catch (...) {
      completion->set_exception(std::current_exception());
    }
  });
  future.get();
}

} // namespace margelo::nitro

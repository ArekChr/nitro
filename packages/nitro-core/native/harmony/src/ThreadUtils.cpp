#include <NitroModules/ThreadUtils.hpp>
#include <NitroModules/UIThreadDispatcher.hpp>
#include <pthread.h>
#include <sstream>
#include <thread>

namespace margelo::nitro {

std::string ThreadUtils::getThreadName() {
  char threadName[64] = {};
  if (pthread_getname_np(pthread_self(), threadName, sizeof(threadName)) == 0 && threadName[0] != '\0') {
    return std::string(threadName);
  }
  std::stringstream stream;
  stream << std::this_thread::get_id();
  return std::string("Thread #") + stream.str();
}

void ThreadUtils::setThreadName(const std::string& name) {
  // Linux limits thread names to 15 characters plus the terminator.
  std::string truncated = name.substr(0, 15);
  pthread_setname_np(pthread_self(), truncated.c_str());
}

bool ThreadUtils::isUIThread() {
  return UIThreadDispatcher().isOnDispatcher();
}

std::shared_ptr<Dispatcher> ThreadUtils::createUIThreadDispatcher() {
  return std::make_shared<UIThreadDispatcher>();
}

} // namespace margelo::nitro

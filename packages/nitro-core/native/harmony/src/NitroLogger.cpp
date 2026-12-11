#include <NitroModules/NitroDefines.hpp>
#include <NitroModules/NitroLogger.hpp>
#include <hilog/log.h>
#include <stdexcept>

namespace margelo::nitro {

// HiLog service domain of Nitro's logs (0x0000-0xFFFF are available to apps).
static constexpr unsigned int NITRO_HILOG_DOMAIN = 0x4E54;

static ::LogLevel levelToHiLogLevel(LogLevel level) {
  switch (level) {
    case LogLevel::Debug:
      return LOG_DEBUG;
    case LogLevel::Info:
      return LOG_INFO;
    case LogLevel::Warning:
      return LOG_WARN;
    case LogLevel::Error:
      return LOG_ERROR;
    default:
      throw std::invalid_argument("Invalid LogLevel!");
  }
}

void Logger::nativeLog([[maybe_unused]] LogLevel level,  //
                       [[maybe_unused]] const char* tag, //
                       [[maybe_unused]] const std::string& message) {
#ifdef NITRO_DEBUG
  std::string combinedTag = "Nitro." + std::string(tag);
  OH_LOG_Print(LOG_APP, levelToHiLogLevel(level), NITRO_HILOG_DOMAIN, combinedTag.c_str(), "%{public}s", message.c_str());
#endif
}

} // namespace margelo::nitro

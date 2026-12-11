#pragma once

#include <napi/native_api.h>

namespace margelo::nitro::harmony {

/**
 * Binds Nitro's UI thread to the ArkTS main thread of `env`.
 * Call it once on that thread, for example from the entry library's N-API `Init`,
 * before Nitro dispatches to the UI thread.
 * @throws If it is called again for another thread.
 */
void initializeUIThread(napi_env env);

} // namespace margelo::nitro::harmony

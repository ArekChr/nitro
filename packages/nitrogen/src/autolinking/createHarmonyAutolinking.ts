import { NitroConfig } from '../config/NitroConfig.js'
import { getImportCode, getImportsCode } from '../syntax/getImportCode.js'
import { createFileMetadataString, isCppFile, isNotDuplicate } from '../syntax/helpers.js'
import type { HybridObjectSpec } from '../syntax/HybridObjectSpec.js'
import type { SourceFile } from '../syntax/SourceFile.js'
import { indent } from '../utils.js'
import type { Autolinking } from './Autolinking.js'
import { createHybridClassRegistration } from './createHybridClassRegistration.js'

function createCMakeExtension(files: readonly SourceFile[]): Omit<SourceFile, 'language'> & { language: 'cmake' } {
  const name = NitroConfig.current.getHarmonyCxxLibName()
  const cppSources = files.filter((file) => (file.platform === 'shared' || file.platform === 'harmony') && isCppFile(file))
  const paths = cppSources.map((file) => {
    const relativePath = [file.platform, file.language, ...file.subdirectory, file.name].join('/')
    return `"\${CMAKE_CURRENT_LIST_DIR}/../${relativePath}"`
  })
  const sources = paths.filter(isNotDuplicate).sort()
  const code = `
${createFileMetadataString(`${name}+autolinking.cmake`, '#')}

target_compile_features(${name} PUBLIC cxx_std_20)
target_include_directories(${name} PRIVATE
  "\${CMAKE_CURRENT_LIST_DIR}/../shared/c++/include"
  "\${CMAKE_CURRENT_LIST_DIR}/c++/include"
  "\${CMAKE_CURRENT_LIST_DIR}/include"
)
target_sources(${name} PRIVATE
  "\${CMAKE_CURRENT_LIST_DIR}/${name}OnLoad.cpp"
  ${indent(sources.join('\n'), '  ')}
)

# The app either adds nitro-core to its CMake build or installs its package config.
if(NOT TARGET nitro-core::NitroModules)
  find_package(nitro-core REQUIRED CONFIG)
endif()
target_link_libraries(${name}
  nitro-core::NitroModules
)
`.trim()
  return {
    language: 'cmake',
    name: `${name}+autolinking.cmake`,
    platform: 'harmony',
    subdirectory: [],
    content: code,
  }
}

function createHybridObjectInitializer(specs: readonly HybridObjectSpec[]): SourceFile[] {
  const config = NitroConfig.current
  const namespace = config.getCxxNamespace('c++')
  const name = `${config.getHarmonyCxxLibName()}OnLoad`
  const registrations = specs.map(createHybridClassRegistration)
  const includes = getImportsCode(
    registrations.flatMap((registration) => registration.imports),
    'implementation'
  )
  const classRegistrations = registrations.map((registration) => registration.registration)
  const headerCode = `
${createFileMetadataString(`${name}.hpp`)}

#pragma once

namespace ${namespace} {
  // Call once before JavaScript looks up this library's HybridObjects.
  void registerAllHybridClasses();
}
`.trim()
  const implementationCode = `
${createFileMetadataString(`${name}.cpp`)}

${getImportCode({ language: 'c++', declaration: config.getCxxHeader(`${name}.hpp`, 'private') })}
#include <NitroModules/HybridClassRegistry.hpp>
${includes}

namespace ${namespace} {
  void registerAllHybridClasses() {
    ${indent(classRegistrations.join('\n'), '    ')}
  }
}
`.trim()
  return [
    {
      name: `${name}.hpp`,
      language: 'c++',
      platform: 'harmony',
      subdirectory: [],
      content: headerCode,
    },
    {
      name: `${name}.cpp`,
      language: 'c++',
      platform: 'harmony',
      subdirectory: [],
      content: implementationCode,
    },
  ]
}

/**
 * Throws if nitro.json cannot build HarmonyOS specs.
 * Call it before generating a spec's files, so the error names the spec and no partial output is written.
 */
export function assertHarmonyConfig(): void {
  const config = NitroConfig.current
  if (config.getRuntimePackageName() === 'react-native-nitro-modules') {
    throw new Error('nitro.json: HarmonyOS specs require `"environment": "bare"` (nitro-core).')
  }
  config.getHarmonyCxxLibName()
}

export function createHarmonyAutolinking(specs: HybridObjectSpec[], files: SourceFile[]): Autolinking {
  return {
    platform: 'harmony',
    sourceFiles: [createCMakeExtension(files), ...createHybridObjectInitializer(specs)],
  }
}

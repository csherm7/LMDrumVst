# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "/Users/codysherman/Library/Application Support/Claude/local-agent-mode-sessions/5d40baf4-df13-4802-aced-d31f4bf282fb/59e1188d-9937-423a-a6f1-3c0f7b89249b/local_e2d2463e-af69-44d0-afdc-52aecca0e3f0/outputs/LMDrumController/build/_deps/juce-src")
  file(MAKE_DIRECTORY "/Users/codysherman/Library/Application Support/Claude/local-agent-mode-sessions/5d40baf4-df13-4802-aced-d31f4bf282fb/59e1188d-9937-423a-a6f1-3c0f7b89249b/local_e2d2463e-af69-44d0-afdc-52aecca0e3f0/outputs/LMDrumController/build/_deps/juce-src")
endif()
file(MAKE_DIRECTORY
  "/Users/codysherman/Library/Application Support/Claude/local-agent-mode-sessions/5d40baf4-df13-4802-aced-d31f4bf282fb/59e1188d-9937-423a-a6f1-3c0f7b89249b/local_e2d2463e-af69-44d0-afdc-52aecca0e3f0/outputs/LMDrumController/build/_deps/juce-build"
  "/Users/codysherman/Library/Application Support/Claude/local-agent-mode-sessions/5d40baf4-df13-4802-aced-d31f4bf282fb/59e1188d-9937-423a-a6f1-3c0f7b89249b/local_e2d2463e-af69-44d0-afdc-52aecca0e3f0/outputs/LMDrumController/build/_deps/juce-subbuild/juce-populate-prefix"
  "/Users/codysherman/Library/Application Support/Claude/local-agent-mode-sessions/5d40baf4-df13-4802-aced-d31f4bf282fb/59e1188d-9937-423a-a6f1-3c0f7b89249b/local_e2d2463e-af69-44d0-afdc-52aecca0e3f0/outputs/LMDrumController/build/_deps/juce-subbuild/juce-populate-prefix/tmp"
  "/Users/codysherman/Library/Application Support/Claude/local-agent-mode-sessions/5d40baf4-df13-4802-aced-d31f4bf282fb/59e1188d-9937-423a-a6f1-3c0f7b89249b/local_e2d2463e-af69-44d0-afdc-52aecca0e3f0/outputs/LMDrumController/build/_deps/juce-subbuild/juce-populate-prefix/src/juce-populate-stamp"
  "/Users/codysherman/Library/Application Support/Claude/local-agent-mode-sessions/5d40baf4-df13-4802-aced-d31f4bf282fb/59e1188d-9937-423a-a6f1-3c0f7b89249b/local_e2d2463e-af69-44d0-afdc-52aecca0e3f0/outputs/LMDrumController/build/_deps/juce-subbuild/juce-populate-prefix/src"
  "/Users/codysherman/Library/Application Support/Claude/local-agent-mode-sessions/5d40baf4-df13-4802-aced-d31f4bf282fb/59e1188d-9937-423a-a6f1-3c0f7b89249b/local_e2d2463e-af69-44d0-afdc-52aecca0e3f0/outputs/LMDrumController/build/_deps/juce-subbuild/juce-populate-prefix/src/juce-populate-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/Users/codysherman/Library/Application Support/Claude/local-agent-mode-sessions/5d40baf4-df13-4802-aced-d31f4bf282fb/59e1188d-9937-423a-a6f1-3c0f7b89249b/local_e2d2463e-af69-44d0-afdc-52aecca0e3f0/outputs/LMDrumController/build/_deps/juce-subbuild/juce-populate-prefix/src/juce-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/Users/codysherman/Library/Application Support/Claude/local-agent-mode-sessions/5d40baf4-df13-4802-aced-d31f4bf282fb/59e1188d-9937-423a-a6f1-3c0f7b89249b/local_e2d2463e-af69-44d0-afdc-52aecca0e3f0/outputs/LMDrumController/build/_deps/juce-subbuild/juce-populate-prefix/src/juce-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()

cmake_minimum_required(VERSION 3.20)
project(Dewcraft LANGUAGES C CXX)
set(COCOS2DX_ROOT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/vendor/cocos2d)
set(CMAKE_MODULE_PATH ${COCOS2DX_ROOT_PATH}/cmake/Modules)
include(CocosBuildSet)
set(BUILD_EDITOR_COCOSTUDIO OFF CACHE BOOL "" FORCE)
set(BUILD_EDITOR_SPINE OFF CACHE BOOL "" FORCE)
set(BUILD_EXTENSIONS OFF CACHE BOOL "" FORCE)
set(CMAKE_CXX_STANDARD 14)
add_compile_options(-Wno-deprecated-declarations -Wno-deprecated-builtins -Wno-error)
add_subdirectory(${COCOS2DX_ROOT_PATH}/cocos engine/core)
set(SRC Classes/AppDelegate.cpp Classes/Game.cpp Classes/Physics.cpp)
if(ANDROID)
    add_library(Dewcraft SHARED ${SRC} android/main.cpp)
    add_subdirectory(${COCOS2DX_ROOT_PATH}/cocos/platform/android engine/platform)
    target_link_libraries(Dewcraft -Wl,--whole-archive cpp_android_spec -Wl,--no-whole-archive)
elseif(IOS)
    set(OS ios/Dewcraft)
    file(GLOB ASSETS "${CMAKE_CURRENT_SOURCE_DIR}/Resources/*")
    list(APPEND ASSETS ${OS}/Images.xcassets ${OS}/LaunchScreen.storyboard)
    add_executable(Dewcraft MACOSX_BUNDLE ${SRC} ${OS}/main.m ${OS}/AppController.mm ${OS}/RootViewController.mm ${ASSETS})
    set_target_properties(Dewcraft PROPERTIES
      RESOURCE "${ASSETS}"
      MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/${OS}/Info.plist"
      XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "studio.dewcraft.game"
      XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1"
      XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon"
      XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "YES"
      XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Automatic")
endif()
target_link_libraries(Dewcraft cocos2d)
target_include_directories(Dewcraft PRIVATE Classes)

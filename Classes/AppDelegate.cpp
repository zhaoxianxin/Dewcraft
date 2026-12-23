#include "AppDelegate.h"
#include "audio/include/AudioEngine.h"
#if CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID
#include "platform/android/jni/JniHelper.h"
#endif
using namespace cocos2d;
Scene* makeGame();
void AppDelegate::initGLContextAttrs() {
    GLContextAttrs attrs = {8, 8, 8, 8, 24, 8, 0};
    GLView::setGLContextAttrs(attrs);
}
bool AppDelegate::applicationDidFinishLaunching() {
    auto director = Director::getInstance();
    auto view = director->getOpenGLView();
    if (!view) {
        view = GLViewImpl::create("Dewcraft");
        director->setOpenGLView(view);
    }
    view->setDesignResolutionSize(400, 760, ResolutionPolicy::FIXED_WIDTH);
    director->setDisplayStats(false);
    director->setAnimationInterval(1.0 / 60);
    auto scene = makeGame();
    director->runWithScene(scene);
#if CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID
    // Scene timers start after the first frame has been rendered and swapped.
    scene->scheduleOnce([](float) {
        JniHelper::callStaticVoidMethod("studio/dewcraft/game/MainActivity", "onGameReady");
    }, 0.f, "Dewcraft.dismissLaunchCover");
#endif
    return true;
}
void AppDelegate::applicationDidEnterBackground() {
    Director::getInstance()->stopAnimation();
    AudioEngine::pauseAll();
}
void AppDelegate::applicationWillEnterForeground() {
    Director::getInstance()->startAnimation();
    AudioEngine::resumeAll();
}

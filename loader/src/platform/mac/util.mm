#include "Geode/utils/file.hpp"
#include <Geode/DefaultInclude.hpp>

using namespace geode::prelude;

#include <Geode/loader/Dirs.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/Utils.hpp>
#include <Geode/binding/GameManager.hpp>
#include <objc/runtime.h>
#include <Geode/utils/web.hpp>
#include <string.h>
#include <arc/sync/oneshot.hpp>
#include <mach-o/utils.h>
#include <sys/sysctl.h>
#include <Geode/cocos/platform/mac/CCApplication.h>
#include <Geode/cocos/actions/CCActionManager.h>

#define CommentType CommentTypeDummy
#import <AppKit/AppKit.h>
#import <Cocoa/Cocoa.h>
#import <Foundation/Foundation.h>
#import <Geode/cocos/platform/mac/EAGLView.h>
#undef CommentType

template <typename T>
NSString* intoNS(T&& input) {
    std::string_view str{input};

    return [[NSString alloc] initWithBytes:str.data() length:str.size() encoding:NSUTF8StringEncoding];
}

bool utils::clipboard::write(ZStringView data) {
    [[NSPasteboard generalPasteboard] clearContents];
    [[NSPasteboard generalPasteboard] setString:intoNS(std::string_view{data})
                                        forType:NSPasteboardTypeString];

    return true;
}

std::string utils::clipboard::read() {
    auto clipboard =
        [[[NSPasteboard generalPasteboard] stringForType:NSPasteboardTypeString] UTF8String];
    if (!clipboard) return std::string("");
    return std::string(clipboard);
}

bool utils::file::openFolder(asp::fs::PathView path) {
    NSURL* folderURL = [NSURL fileURLWithPath:intoNS(path.string())];
    [[NSWorkspace sharedWorkspace] openURL:folderURL];
    return true;
}

void utils::web::openLinkUnsafe(ZStringView url) {
    [[NSWorkspace sharedWorkspace]
        openURL:[NSURL URLWithString:intoNS(url)]];
}

/*@interface FileDialog : NSObject
+ (Result<asp::fs::Path>)importDocumentWithMode:(file::PickMode)mode options:(file::FilePickOptions const&)options mult:(bool)mult;
+ (Result<std::vector<asp::fs::Path>>)importDocumentsWithOptions:(file::FilePickOptions const&)options;
@end

@implementation FileDialog

+ (Result<asp::fs::Path>)importDocumentWithMode:(file::PickMode)mode options:(file::FilePickOptions const&)options mult:(bool)mult {
    NSOpenPanel* panel = [NSOpenPanel openPanel];
    // TODO: [panel setAllowedFileTypes:@[]];

    if (options.defaultPath) {
        auto defaultPath = [NSString stringWithCString:options.defaultPath->c_str() encoding:NSUTF8StringEncoding];
        [panel setDirectoryURL: [NSURL fileURLWithPath: defaultPath]];
    }

    panel.allowsMultipleSelection = mult;

    int result = [panel runModal];
    if (result == NSFileHandlingPanelOKButton) {
        auto fileUrl = [[panel URLs] objectAtIndex:0];
        auto path = std::string([[fileUrl path] UTF8String], [[fileUrl path] lengthOfBytesUsingEncoding:NSUTF8StringEncoding]);
        return Ok(asp::fs::Path(path));
    } else {
        return Err(result);
    }
}

@end*/

namespace {
    using FileResult = Result<std::vector<asp::fs::Path>>;
}

@interface FileDialog : NSObject
+(Result<std::vector<asp::fs::Path>>) filePickerWithMode:(file::PickMode)mode options:(file::FilePickOptions const&)options multiple:(bool)mult;
+(void) dispatchFilePickerWithMode:(file::PickMode)mode options:(file::FilePickOptions const&)options multiple:(bool)mult onCompletion:(void(^)(FileResult&&))onCompletion;
@end

@implementation FileDialog
+(Result<std::vector<asp::fs::Path>>) filePickerWithMode:(file::PickMode)mode options:(file::FilePickOptions const&)options multiple:(bool)mult {
    NSSavePanel* panel;
    if (mode == file::PickMode::SaveFile)
        panel = [NSSavePanel savePanel];
    else
        panel = [NSOpenPanel openPanel];

    [panel setCanCreateDirectories: TRUE];


    // default path
    if (options.defaultPath) {
        auto path = options.defaultPath.value();

        if (path.isDir() || mode == file::PickMode::OpenFolder) {
            auto defaultPath = intoNS(path.string());
            [panel setDirectoryURL: [NSURL fileURLWithPath: defaultPath]];
        } else if (path.parent().has_value()) {
            auto defaultPath = intoNS(path.parent().value().string());
            auto name = intoNS(path.filename().value());

            [panel setDirectoryURL: [NSURL fileURLWithPath: defaultPath]];
            [panel setNameFieldStringValue: name];
        } else if (parent.filename().has_value()) {
            auto name = intoNS(path.filename().value());

            [panel setNameFieldStringValue: name];
        }
    }

    // title
    if (mode != file::PickMode::SaveFile) {
        auto openPanel = (NSOpenPanel*)panel;

        if (mode == file::PickMode::OpenFile){
            [openPanel setCanChooseDirectories: NO];
            [openPanel setCanChooseFiles: YES];
        }
        else {
            [openPanel setCanChooseDirectories: YES];
            [openPanel setCanChooseFiles: NO];
        }

        [openPanel setAllowsMultipleSelection: mult];

        if (options.filters.size() > 0) {
            NSMutableArray* allowedFileTypes = [NSMutableArray new];
            for (auto& filter : options.filters) {
                for (auto& ext : filter.files) {
                    if (ext.size() > 2 && strncmp(ext.c_str(), "*.", 2) == 0)
                        [allowedFileTypes addObject: intoNS(ext.substr(2))];
                    else
                        [allowedFileTypes addObject: intoNS(ext)];
                }
            }
            [openPanel setAllowedFileTypes: allowedFileTypes];
        }
    }

    // run thing

    int result = [panel runModal];

    if (result == NSModalResponseOK) {
        std::vector<asp::fs::Path> fileURLs;
        if (mode == file::PickMode::SaveFile) {
            fileURLs.push_back(std::string([[[panel URL] path] UTF8String]));
        }
        else {
            auto openPanel = (NSOpenPanel*)panel;

            for (NSURL* i in openPanel.URLs) {
                fileURLs.push_back(std::string(i.path.UTF8String));
            }
        }
        return Ok(fileURLs);
    } else {
        return Err("File picker cancelled");
    }
}

+(void) dispatchFilePickerWithMode:(file::PickMode)mode options:(file::FilePickOptions const&)options multiple:(bool)mult onCompletion:(void(^)(FileResult&&))onCompletion {
    file::FilePickOptions optionsCopy = options;
    dispatch_async(dispatch_get_main_queue(), ^{
        auto result = [self filePickerWithMode:mode options:optionsCopy multiple:mult];
        onCompletion(std::move(result));
    });
}

@end

GEODE_DLL arc::Future<Result<std::optional<asp::fs::Path>>> file::pick(file::PickMode mode, file::FilePickOptions options) {
    auto [tx, rx] = arc::oneshot::channel<FileResult>();
    __block auto sender = std::move(tx);

    dispatch_async(dispatch_get_main_queue(), ^{
        auto result = [FileDialog filePickerWithMode:mode options:options multiple:false];
        (void) sender.send(std::move(result));
    });

    auto recvResult = co_await rx.recv();
    if (!recvResult) {
        co_return Err("Error occurred while picking file");
    }

    auto res = std::move(recvResult).unwrap();
    if (!res) {
        auto err = std::move(res).unwrapErr();
        if (err == "File picker cancelled") {
            co_return Ok(std::nullopt);
        }
        co_return Err(std::move(err));
    }

    auto paths = std::move(res).unwrap();
    if (paths.empty()) {
        co_return Ok(std::nullopt);
    }
    co_return Ok(std::move(paths[0]));
}

GEODE_DLL arc::Future<Result<std::vector<asp::fs::Path>>> file::pickMany(file::FilePickOptions options) {
    auto [tx, rx] = arc::oneshot::channel<FileResult>();
    __block auto sender = std::move(tx);

    dispatch_async(dispatch_get_main_queue(), ^{
        auto result = [FileDialog filePickerWithMode:file::PickMode::OpenFile options:options multiple:true];
        (void) sender.send(std::move(result));
    });

    auto recvResult = co_await rx.recv();
    if (!recvResult) {
        co_return Err("Error occurred while picking file");
    }

    auto res = std::move(recvResult).unwrap();
    if (!res) {
        auto err = std::move(res).unwrapErr();
        if (err == "File picker cancelled") {
            co_return Ok(std::vector<asp::fs::Path>{});
        }
        co_return Err(std::move(err));
    }

    co_return Ok(std::move(res).unwrap());
}

void cocos::setMousePos(cocos2d::CCPoint const& pos) {
    static Class eaglViewClass = objc_getClass("EAGLView");

    id glview = [eaglViewClass sharedEGLView];
    NSWindow* window = [glview window];
    if (!glview || !window) return;

    const auto winSize = CCDirector::get()->getWinSize();
    const auto npos = pos / winSize;
    const auto viewPos = NSPoint {
        npos.x * [glview getWidth],
        npos.y * [glview getHeight]
    };

    const auto windowPos = [glview convertPoint:viewPos toView:nil];
    const auto screenPos = [window convertPointToScreen:windowPos];
    const auto height = [[[NSScreen screens] firstObject] frame].size.height;
    CGWarpMouseCursorPosition(CGPointMake(screenPos.x, height - screenPos.y));
    CGAssociateMouseAndMouseCursorPosition(true);

    //make sure mouse-pos cache isn't stale. y is flipped to match storeEventPoint's impl
    auto cls = object_getClass(glview);
    auto ivarX = class_getInstanceVariable(cls, "_mouseX");
    auto ivarY = class_getInstanceVariable(cls, "_mouseY");
    if (!ivarX || !ivarY) return;

    *reinterpret_cast<float*>(reinterpret_cast<intptr_t>(glview) + ivar_getOffset(ivarX)) = viewPos.x;
    *reinterpret_cast<float*>(reinterpret_cast<intptr_t>(glview) + ivar_getOffset(ivarY)) = [glview getHeight] - viewPos.y;
}

asp::fs::Path dirs::getGameDir() {
    static auto path = [] -> asp::fs::Path {
        std::array<char, PATH_MAX> gddir;

        uint32_t out = PATH_MAX;
        _NSGetExecutablePath(gddir.data(), &out);

        asp::fs::Path gdpath = gddir.data();
        return gdpath.parent()->parent().value();
    }();

    return path;
}

asp::fs::Path dirs::getSaveDir() {
    static auto path = [] {
        NSArray *paths = NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES);
        NSString *applicationSupportDirectory = [paths firstObject];

        asp::fs::Path supportPath = [applicationSupportDirectory UTF8String];
        auto currentPath = supportPath / "GeometryDash";
        return currentPath;
    }();

    return path;
}

asp::fs::Path dirs::getResourcesDir() {
    return dirs::getGameDir() / "Resources";
}

asp::fs::Path dirs::getGeodeInternalDir() {
    return dirs::getGeodeDir();
}

void geode::utils::game::exit(bool save) {
    if (CCApplication::sharedApplication() &&
        (GameManager::get()->m_playLayer || GameManager::get()->m_levelEditorLayer)) {
        log::error("Cannot exit in PlayLayer or LevelEditorLayer!");
        return;
    }

    class Exit : public CCObject {
    public:
        void shutdown() {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wobjc-method-access"
            // event will be called through shutdownGame
            // GameEvent(GameEventType::Exiting).send();
            [[[NSClassFromString(@"AppControllerManager") sharedInstance] controller] shutdownGame];
#pragma clang diagnostic pop
        }

        void shutdownNoSave() {
            // this crashes due to being called from non starting thread :(
            GameEvent(GameEventType::Exiting).send();
            std::exit(0); // i don't know if this is the best
        }
    };

    CCDirector::get()->getActionManager()->addAction(CCSequence::create(
        CCDelayTime::create(0.5f),
        CCCallFunc::create(nullptr, save ? callfunc_selector(Exit::shutdown) : callfunc_selector(Exit::shutdownNoSave)),
        nullptr
    ), CCDirector::get()->getRunningScene(), false);
}

void geode::utils::game::restart(bool saveData, bool safeMode) {
    if (CCApplication::sharedApplication() &&
        (GameManager::get()->m_playLayer || GameManager::get()->m_levelEditorLayer)) {
        log::error("Cannot restart in PlayLayer or LevelEditorLayer!");
        return;
    }

    static bool s_safeMode = safeMode;
    s_safeMode = safeMode;

    auto restart = +[] {
        log::info("Restarting game...");
        auto gdExec = dirs::getGameDir() / "MacOS" / "Geometry Dash";

        NSTask *task = [NSTask new];
        [task setLaunchPath: intoNS(gdExec.string())];

        if (s_safeMode) {
            [task setArguments: @[@"--geode:safe-mode"]];
        }

        [task launch];
    };

    std::atexit(restart);
    exit(saveData);
}

void geode::utils::game::launchLoaderUninstaller(bool deleteSaveData) {
    log::error("Launching Geode uninstaller is not supported on macOS");
}

Result<> geode::hook::addObjcMethod(char const* className, char const* selectorName, void* imp) {
    auto cls = objc_getClass(className);
    if (!cls)
        return Err("Class not found");

    auto sel = sel_registerName(selectorName);

    class_addMethod(cls, sel, (IMP)imp, "v@:");

    return Ok();
}
Result<void*> geode::hook::getObjcMethodImp(char const* className, char const* selectorName) {
    auto cls = objc_getClass(className);
    if (!cls)
        return Err("Class not found");

    auto sel = sel_registerName(selectorName);

    auto method = class_getInstanceMethod(cls, sel);
    if (!method)
        return Err("Method not found");

    return Ok((void*)method_getImplementation(method));
}

Result<void*> geode::hook::replaceObjcMethod(char const* className, char const* selectorName, void* imp) {
    auto cls = objc_getClass(className);
    if (!cls)
        return Err("Class not found");

    auto sel = sel_registerName(selectorName);

    auto method = class_getInstanceMethod(cls, sel);
    if (!method)
        return Err("Method not found");

    auto oldImp = method_setImplementation(method, (IMP)imp);

    return Ok((void*)oldImp);
}

bool geode::utils::permission::getPermissionStatus(Permission permission) {
    return true; // unimplemented
}

void geode::utils::permission::requestPermission(Permission permission, geode::Function<void(bool)> callback) {
    callback(true); // unimplemented
}

#include "../../utils/thread.hpp"

static std::optional<std::string> getNameFromOs() {
    char buf[64];
    int result = pthread_getname_np(pthread_self(), buf, sizeof(buf));
    if (result != 0 || buf[0] == '\0') return std::nullopt;

    return buf;
}

std::string geode::utils::thread::getDefaultName() {
    // try to request name from the OS first, fallback to a simple format if fails
    if (auto name = getNameFromOs()) {
        return *name;
    }

    uint64_t tid = 0ul;
    pthread_threadid_np(nullptr, &tid);
    return fmt::format("Thread #{}", tid);
}

void geode::utils::thread::platformSetName(ZStringView name) {
    pthread_setname_np(name.c_str());
}

float geode::utils::getDisplayFactor() {
    // while this is also accessible from the NSWindow, the game uses the value in EAGLView
    // return [[[NSApplication sharedApplication] mainWindow] backingScaleFactor];
    static Class eaglViewClass = objc_getClass("EAGLView");
    return [[eaglViewClass sharedEGLView] getBackingFactor];
}

std::string geode::utils::getEnvironmentVariable(ZStringView name) {
    auto result = std::getenv(name.c_str());
    return result ? result : "";
}

std::string geode::utils::formatSystemError(int code) {
    return strerror(code);
}

cocos2d::CCRect geode::utils::getSafeAreaRect() {
    auto winSize = cocos2d::CCDirector::sharedDirector()->getWinSize();
    return cocos2d::CCRect(0.0f, 0.0f, winSize.width, winSize.height);
}

double geode::utils::getInputTimestamp() {
    return [[NSProcessInfo processInfo] systemUptime];
}

bool cocos2d::CCImage::saveToFile(const char* pszFilePath, bool bIsToRGB) {
    uint8_t* data = m_pData;
    bool usePNG = std::string_view(pszFilePath).ends_with(".png");
    int channels = !usePNG || bIsToRGB || !m_bHasAlpha ? 3 : 4;
    if (channels == 3) {
        data = new uint8_t[m_nWidth * m_nHeight * 3];
        for (uint32_t i = 0; i < m_nWidth * m_nHeight; i++) {
            data[i * 3] = m_pData[i * 4];
            data[i * 3 + 1] = m_pData[i * 4 + 1];
            data[i * 3 + 2] = m_pData[i * 4 + 2];
        }
    }

    CGDataProviderRef provider = CGDataProviderCreateWithData(nullptr, data, m_nWidth * m_nHeight * channels, nullptr);
    if (!provider) {
        if (data != m_pData) {
            delete[] data;
        }
        return false;
    }

    CGColorSpaceRef colorSpace = CGColorSpaceCreateDeviceRGB();
    if (!colorSpace) {
        CGDataProviderRelease(provider);
        if (data != m_pData) {
            delete[] data;
        }
        return false;
    }

    CGImageRef imageRef = CGImageCreate(
        m_nWidth,
        m_nHeight,
        8,
        channels * 8,
        m_nWidth * channels,
        colorSpace,
        channels == 4 ? kCGImageAlphaPremultipliedLast : kCGImageAlphaNone,
        provider,
        nullptr,
        false,
        kCGRenderingIntentDefault
    );
    if (!imageRef) {
        CGDataProviderRelease(provider);
        CGColorSpaceRelease(colorSpace);
        if (data != m_pData) {
            delete[] data;
        }
        return false;
    }

    CFStringRef file = CFStringCreateWithCString(kCFAllocatorDefault, pszFilePath, kCFStringEncodingUTF8);
    if (!file) {
        CGImageRelease(imageRef);
        CGDataProviderRelease(provider);
        CGColorSpaceRelease(colorSpace);
        if (data != m_pData) {
            delete[] data;
        }
        return false;
    }

    CFURLRef url = CFURLCreateWithFileSystemPath(kCFAllocatorDefault, file, kCFURLPOSIXPathStyle, false);
    CFRelease(file);
    if (!url) {
        CGImageRelease(imageRef);
        CGDataProviderRelease(provider);
        CGColorSpaceRelease(colorSpace);
        if (data != m_pData) {
            delete[] data;
        }
        return false;
    }

    CGImageDestinationRef destination = CGImageDestinationCreateWithURL(url, usePNG ? kUTTypePNG : kUTTypeJPEG, 1, nullptr);
    CFRelease(url);
    if (!destination) {
        CGImageRelease(imageRef);
        CGDataProviderRelease(provider);
        CGColorSpaceRelease(colorSpace);
        if (data != m_pData) {
            delete[] data;
        }
        return false;
    }

    CGImageDestinationAddImage(destination, imageRef, nullptr);
    bool success = CGImageDestinationFinalize(destination);
    CFRelease(destination);
    CGImageRelease(imageRef);
    CGDataProviderRelease(provider);
    CGColorSpaceRelease(colorSpace);
    if (data != m_pData) {
        delete[] data;
    }
    return success;
}

bool geode::utils::platform::isWine() {
    return false;
}

bool isRosetta() {
#if defined(GEODE_IS_ARM_MAC)
    return false;
#else
    int translated = 0;
    size_t size = 0;

    sysctlbyname("sysctl.proc_translated", nullptr, &size, nullptr, 0);
    if (sysctlbyname("sysctl.proc_translated", &translated, &size, nullptr, 0) == 0) {
        if (translated == 1) {
            return true;
        }
    }

    return false;
#endif
}

const char* currentArchName() {
    #if defined(GEODE_IS_ARM_MAC)
        return "arm64";
    #elif defined(GEODE_IS_INTEL_MAC)
        return "x86_64";
    #else
        #error "Unsupported architecture!"
    #endif
}

// https://stackoverflow.com/questions/11072804/how-do-i-determine-the-os-version-at-runtime-in-os-x-or-ios-without-using-gesta
PlatformDetails geode::utils::platform::getDetails() {
    PlatformDetails details;

    auto version = [[NSProcessInfo processInfo] operatingSystemVersion];
    details.majorVersion = version.majorVersion;
    details.minorVersion = version.minorVersion;
    details.patchVersion = version.patchVersion;
    details.arch = currentArchName();
    details.rosetta = isRosetta();
    return details;
}

std::string geode::utils::platform::getString() {
    auto details = getDetails();
    auto rosettaText = details.rosetta ? " (Rosetta)" : "";
    return fmt::format("MacOS {}{} {}.{}.{}", details.arch, rosettaText, details.majorVersion, details.minorVersion, details.patchVersion);
}

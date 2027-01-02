#include "LazyNameplate.hpp"
#include <string_view>
#include <filesystem>
#include <arc/future/Future.hpp>
#include "RLNetworkUtils.hpp"
#include "utils/RLData.hpp"

using namespace geode::prelude;
using namespace rl;

// TODO: Switch format over to CCImage::kFmtWebp
static constexpr bool kUsingWebp = false;
static constexpr LazySprite::Format kFormat =
    kUsingWebp ? CCImage::kFmtWebp : CCImage::kFmtPng;

static constexpr std::string_view kFormatExt =
    kUsingWebp ? "webp" : "png";

static std::filesystem::path toStdPath(asp::fs::Path const& path) {
    return std::filesystem::path(path.string());
}

static LazySprite::Format guessFormat(std::string_view urlOrPath) {
    if (urlOrPath.ends_with(".png"))
        return CCImage::kFmtPng;
    else if (urlOrPath.ends_with(".webp"))
        return CCImage::kFmtWebp;
    else if (urlOrPath.ends_with(".jpg"))
        return CCImage::kFmtJpg;
    else {
        log::debug("Unknown image format for icon '{}'", urlOrPath);
        return CCImage::kFmtUnKnown;
    }
}

static std::string getNameplateURL(int nameplateId) {
    return fmt::format(
        "{}/nameplates/banner/nameplate_{}.{}",
        rl::BASE_API_URL,
        nameplateId,
        kFormatExt
    );
}

asp::fs::Path rl::getNameplateCachePath(int nameplateId) {
    return rl::getNameplateCacheDir() /
        fmt::format("nameplate_{}.{}", nameplateId, kFormatExt);
}

static asp::fs::Path getNullIcon() {
    // TODO: Handle cases of invalid icons.
    return rl::getIconsCacheDir() / "icon_null.png";
}

asp::fs::Path rl::getIconsCachePath(std::string const& url) {
    const size_t slashPos = url.rfind('/');

    if (slashPos == std::string::npos)
        return getNullIcon();

    auto filename = std::string_view(url).substr(slashPos + 1);

    // TODO: Check for attempted path escaping.
    return rl::getIconsCacheDir() / filename;
}

static LazySprite* initLazyNameplate(LazySprite* lazy, int id) {
    if (rl::hasNameplateCache(id)) {
        async::spawn([lazy = Ref(lazy), id] () -> arc::Future<> {
            auto cachePath = rl::getNameplateCachePath(id);
            lazy->loadFromFile(cachePath, kFormat, true);
            co_return;
        });

        return lazy;
    }

    // Load the nameplate from the source.
    async::spawn([lazy = WeakRef(lazy), id] () -> arc::Future<> {
        std::string url = getNameplateURL(id);
        auto response = co_await web::WebRequest().get(url);

        if (!response.ok()) {
            log::error(
                "Failed to fetch nameplate '{}': {}",
                id,
                response.errorMessage()
            );
            co_return;
        }

        if (auto body = response.string()) {
            Loader::get()->queueInMainThread(
                [lazy, data = body.unwrap()] () {
                    if (auto spr = lazy.lock()) {
                        auto* ptr =
                            reinterpret_cast<const uint8_t*>(data.c_str());

                        spr->loadFromData(ptr, data.size(), kFormat);
                    }
                }
            );

            if (rl::saveNameplateCache(id, body.unwrap()))
                log::info("Saved nameplate '{}' to disk", id);
            else
                log::warn("Failed to save nameplate '{}' to disk", id);
        }

        co_return;
    });

    return lazy;
}

static LazySprite* initLazyIcon(LazySprite* lazy, std::string url) {
    auto path = rl::getIconsCachePath(url);

    if (std::filesystem::exists(toStdPath(path))) {
        async::spawn(
            [lazy = Ref(lazy), path = std::move(path)] () -> arc::Future<> {
                auto extension = path.extension();
                const auto format = guessFormat(extension.value_or(""));

                lazy->loadFromFile(path, format, true);
                co_return;
            }
        );

        return lazy;
    }

    // Load the icon from the source.
    async::spawn(
        [lazy = WeakRef(lazy), url = std::move(url)] () -> arc::Future<> {
            auto response = co_await web::WebRequest().get(url);

            if (!response.ok()) {
                log::error(
                    "Failed to fetch icon '{}': {}",
                    url,
                    response.errorMessage()
                );
                co_return;
            }

            if (auto body = response.string()) {
                Loader::get()->queueInMainThread(
                    [lazy, data = body.unwrap(), format = guessFormat(url)] () {
                        if (auto spr = lazy.lock()) {
                            auto* ptr =
                                reinterpret_cast<const uint8_t*>(data.c_str());

                            spr->loadFromData(ptr, data.size(), format);
                        }
                    }
                );

                if (rl::saveIconsCache(url, body.unwrap()))
                    log::info("Saved icon '{}' to disk", url);
                else
                    log::warn("Failed to save icon '{}' to disk", url);
            }

            co_return;
        }
    );

    return lazy;
}

////////////////////////////////////////////////////////////////////////////////
// LazyNameplate

LazySprite* LazyNameplate::create(
    cocos2d::CCSize size,
    int id,
    RLLazyImageOpts const& opts
) {
    LazySprite* lazy = LazySprite::create(size, opts.loadingCircle);

    if (opts.autoResize)
        lazy->setAutoResize(true);

    if (auto pos = opts.position)
        lazy->setPosition(*pos);

    return initLazyNameplate(lazy, id);
}

LazySprite* LazyNameplate::create(
    cocos2d::CCSize size,
    int id,
    bool loadingCircle
) {
    LazySprite* lazy = LazySprite::create(size, loadingCircle);

    return initLazyNameplate(lazy, id);
}

////////////////////////////////////////////////////////////////////////////////
// LazyIcon

LazySprite* LazyIcon::create(
    cocos2d::CCSize size,
    std::string url,
    RLLazyImageOpts const& opts
) {
    LazySprite* lazy = LazySprite::create(size, opts.loadingCircle);

    if (opts.autoResize)
        lazy->setAutoResize(true);

    if (auto pos = opts.position)
        lazy->setPosition(*pos);

    return initLazyIcon(lazy, std::move(url));
}

LazySprite* LazyIcon::create(
    cocos2d::CCSize size,
    std::string url,
    bool loadingCircle
) {
    LazySprite* lazy = LazySprite::create(size, loadingCircle);

    return initLazyIcon(lazy, std::move(url));
}

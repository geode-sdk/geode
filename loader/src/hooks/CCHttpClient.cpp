#include <Geode/modify/CCHttpClient.hpp>
#include <Geode/Bindings.hpp>
using namespace geode::prelude;

class $modify(CCHttpClient) {
    void send(CCHttpRequest* req) {
        std::string url = req->getUrl();

        constexpr auto NEO_PS_URL = "https://neops.x10.mx/database";

        // Redirect Newgrounds audio downloads
        if (url.starts_with("https://www.newgrounds.com/audio/download/")) {
            auto path = url.substr(
                std::string("https://www.newgrounds.com/audio/download/").length()
            );

            req->setUrl(
                fmt::format("{}/music/{}", NEO_PS_URL, path).c_str()
            );

            return CCHttpClient::send(req);
        }

        // Redirect Geometry Dash server requests
        constexpr auto GD_SERVER = "https://www.boomlings.com/database/";

        if (url.starts_with(GD_SERVER)) {
            url.replace(
                0,
                std::string(GD_SERVER).length(),
                NEO_PS_URL
            );

            req->setUrl(url.c_str());
        }

        return CCHttpClient::send(req);
    }
};

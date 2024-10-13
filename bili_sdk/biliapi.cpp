#include "biliapi.h"
#include <iostream>

namespace biliapi {

    void from_json(const nlohmann::json& j, VideoPage& videopage_) {
        videopage_.cid = j["cid"].get<uint64_t>();
        videopage_.page = j["page"].get<uint32_t>();
        videopage_.part = j["part"].get<std::string>();
        videopage_.duration = j["duration"].get<uint32_t>();
    }

    void from_json(const nlohmann::json& j, VideoPagelistResult& videopagelist_) {
        videopagelist_.code = j["code"].get<int>();
        videopagelist_.data = j["data"].get<std::vector<VideoPage>>();
    }

    /*void from_json(const nlohmann::json& j, DashAudioInfo& dashaudioinfo_) {
        dashaudioinfo_.id = j["id"].get<uint32_t>();
        dashaudioinfo_.baseUrl = j["baseUrl"].get<std::string>();
        dashaudioinfo_.base_url = j["baseUrl"].get<std::string>();
        dashaudioinfo_.backupUrl = j["backupUrl"].get<std::vector<std::string>>();
        dashaudioinfo_.backup_url = j["backup_url"].get<std::vector<std::string>>();
        dashaudioinfo_.bandwidth = j["bandwidth"].get<uint32_t>();
        dashaudioinfo_.codecs = j["codecs"].get<std::string>();
    }

    void from_json(const nlohmann::json& j, DashInfo& dashinfo_) {
        dashinfo_.code = j["code"].get<int>();
        auto dash = j["data"]["dash"];
        dashinfo_.duration = dash["duration"].get<uint32_t>();
        dashinfo_.audioInfos = dash["audio"].get<DashAudioInfos>();
    }*/

    void from_json(const nlohmann::json& j, DurlInfo& durlinfo_) {
        durlinfo_.order = j["order"].get<uint32_t>();
        durlinfo_.length = j["length"].get<uint64_t>();
        durlinfo_.size = j["size"].get<uint64_t>();
        durlinfo_.url = biliapi::util::s2ws(j["url"].get<std::string>());
    }

    void from_json(const nlohmann::json& j, VideoInfo& videoinfo_) {
        videoinfo_.code = j["code"].get<int>();
        auto data = j["data"];
        videoinfo_.timelength = data["timelength"].get<uint64_t>();
        videoinfo_.durlInfos = data["durl"].get<DurlInfos>();
    }

    void from_json(const nlohmann::json& j, Owner& owner_) {
        owner_.mid = j["mid"].get<uint64_t>();
        owner_.name = j["name"].get<std::string>();
        owner_.face = j["face"].get<std::string>();
    }

    void from_json(const nlohmann::json& j, BasicVideoInfo& basicvideoinfo_) {
        basicvideoinfo_.code = j["code"].get<int>();
        auto data = j["data"];
        basicvideoinfo_.aid = data["aid"].get<uint64_t>();
        basicvideoinfo_.videos = data["videos"].get<uint32_t>();
        basicvideoinfo_.pic = data["pic"].get<std::string>();
        basicvideoinfo_.title = data["title"].get<std::string>();
        basicvideoinfo_.desc = data["desc"].get<std::string>();
        basicvideoinfo_.owner = data["owner"].get<Owner>();
    }

    void from_json(const nlohmann::json& j, LiveInfo& liveinfo_) {
        liveinfo_.code = j["code"].get<int>();
        auto data = j["data"];
        liveinfo_.uid = data["uid"].get<uint64_t>();
        liveinfo_.room_id = data["room_id"].get<uint64_t>();
        liveinfo_.attention = data["attention"].get<uint32_t>();
        liveinfo_.online = data["online"].get<uint32_t>();
        liveinfo_.live_status = data["live_status"].get<int>();
        liveinfo_.background = data["background"].get<std::string>();
        liveinfo_.title = data["title"].get<std::string>();
        liveinfo_.user_cover = data["user_cover"].get<std::string>();
    }

    void from_json(const nlohmann::json& j, LiveStreamInfo& livestreaminfo_) {
        livestreaminfo_.code = j["code"].get<int>();
        livestreaminfo_.url = j["data"]["durl"][0]["url"].get<std::string>();
    }

    void Init() {
        wbi::InitWBI();
    }

    std::tuple<int, std::string> Get(const std::string& url, nlohmann::json& params) {
        const auto header = cpr::Header {
            {"User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/129.0.0.0 Safari/537.36"},
            {"Referer", "https://www.bilibili.com/"},
        };
        if (params.empty()) {
            auto rep = cpr::Get(
                cpr::Url{ url },
                header
            );
            return std::make_tuple((int)rep.error.code, rep.text); 
        } else {
            auto rep = cpr::Get(
                cpr::Url{ url + "?" + biliapi::util::Json2UrlEncode(params) },
                header
            );
            return std::make_tuple((int)rep.error.code, rep.text);    
        }
    }

    std::vector<uint64_t> GetCidListFromBvid(const std::string& bvid) {
        auto params = nlohmann::json{ {"bvid", bvid} };
        auto [code, ret] = GetInfo<VideoPagelistResult>("https://api.bilibili.com/x/player/pagelist", params, Get);
        if (code) {
            // TODO: handle error
            return {};
        }
        std::vector<uint64_t> cidList;
        auto data = ret->data;
        std::transform(data.begin(), data.end(), std::back_inserter(cidList), [](const VideoPage& page) {
            return page.cid;
        });
        return cidList;
    }

    VideoInfoPtr GetVideoInfo(const std::string& bvid, uint64_t cid) {
        // html5 返回的视频url不需要鉴权
        auto params = nlohmann::json{
            {"bvid", bvid},
            {"cid", cid},
            {"platform", "html5"}
        };
        auto [code, ret] = GetInfo<VideoInfo>("https://api.bilibili.com/x/player/wbi/playurl", params, biliapi::wbi::Get);
        if (code) {
            // TODO: handle error
            return nullptr;
        }
        return ret;
    }

    BasicVideoInfoPtr GetBasicVideoInfo(const std::string& bvid) {
        auto params = nlohmann::json{ {"bvid", bvid} };
        auto [code, ret] = GetInfo<BasicVideoInfo>("https://api.bilibili.com/x/web-interface/view", params, biliapi::wbi::Get);
        if (code) {
            // TODO: handle error
            return nullptr;
        }
        return ret;
    }

    LiveInfoPtr GetLiveInfo(uint64_t room_id) {
        auto params = nlohmann::json{ {"room_id", room_id} };
        auto [code, ret] = GetInfo<LiveInfo>("https://api.live.bilibili.com/room/v1/Room/get_info", params, Get);
        if (code) {
            // TODO: handle error
            return nullptr;
        }
        return ret;
    }

    LiveStreamInfoPtr GetLiveStreamInfo(uint64_t cid) {
        auto params = nlohmann::json{ {"cid", cid} };
        auto [code, ret] = GetInfo<LiveStreamInfo>("https://api.live.bilibili.com/room/v1/Room/playUrl", params, Get);
        if (code) {
            // TODO: handle error
            return nullptr;
        }
        return ret;
    }

    namespace wbi {
        void InitWBI() {
            auto[img_key, sub_key] = Get_wbi_key();
            mixin_key = Get_mixin_key(img_key, sub_key);
            buvid3 = Get_buvid3();
        }

        std::pair<std::string, std::string> Get_wbi_key() {
            auto [code, data] = biliapi::Get("https://api.bilibili.com/x/web-interface/nav");
            if (code) {
                // TODO: handle error
                return {"", ""};
            }
            nlohmann::json json = nlohmann::json::parse(data);

            const std::string img_url = json["data"]["wbi_img"]["img_url"];
            const std::string sub_url = json["data"]["wbi_img"]["sub_url"];

            std::string img_key = img_url.substr(img_url.find("wbi/") + 4, img_url.find(".png") - img_url.find("wbi/") - 4);
            std::string sub_key = sub_url.substr(sub_url.find("wbi/") + 4, sub_url.find(".png") - sub_url.find("wbi/") - 4);
        
            return {img_key, sub_key};
        }

        std::string Get_mixin_key(const std::string& img_key, const std::string& sub_key) {
            std::string raw_wbi_key_str = img_key + sub_key;
            std::string result;

            std::ranges::for_each(MIXIN_KEY_ENC_TAB_, [&result, &raw_wbi_key_str](const uint8_t x) {
                result.push_back(raw_wbi_key_str.at(x));
            });

            return result.substr(0, 32);
        }

        std::string Get_buvid3() {
            auto [code, data] = biliapi::Get("https://api.bilibili.com/x/frontend/finger/spi");
            if (code) {
                // TODO: handle error
                return "";
            }
            nlohmann::json json = nlohmann::json::parse(data);

            return json["data"]["b_3"];
        }

        void Sign(nlohmann::json& Params) {
            Params["wts"] = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();

            const std::string encode_str = biliapi::util::Json2UrlEncode(Params).append(mixin_key);
            Params["w_rid"] =  biliapi::util::GetMd5Hex(encode_str);
        }

        std::tuple<int, std::string> Get(const std::string& url,  nlohmann::json& params) {
            const auto header = cpr::Header {
                {"User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/129.0.0.0 Safari/537.36"},
                {"Referer", "https://www.bilibili.com/"},
                {"Cookie", "buvid3=" + buvid3}
            };
            Sign(params);
            auto rep = cpr::Get(
                cpr::Url{ url + "?" + biliapi::util::Json2UrlEncode(params) },
                header
            );
            return std::make_tuple((int)rep.error.code, rep.text);
        }
    }

    namespace search {
        void from_json(const nlohmann::json& j, Author& author_) {
            author_.mid = j["mid"].get<uint64_t>();
            author_.name = j["name"].get<std::string>();
        }

        void from_json(const nlohmann::json& j, Video& video_) {
            video_.title = biliapi::util::RemoveKeywordTag(j["title"].get<std::string>());
            video_.aid = j["aid"].get<uint64_t>();
            video_.bvid = j["bvid"].get<std::string>();
            std::string name = j["author"].get<std::string>();
            uint64_t mid = j["mid"].get<uint64_t>();
            video_.author = Author{mid, name};
            video_.duration = j["duration"].get<std::string>();
            video_.play = j["play"].get<uint32_t>();
        }

        void from_json(const nlohmann::json& j, SearchResult& searchresult_) {
            searchresult_.code = j["code"].get<int>();
            auto data = j["data"];
            searchresult_.videos = data["result"].get<Videos>();
            uint32_t page = data["page"].get<uint32_t>();
            uint32_t pagesize = data["pagesize"].get<uint32_t>();
            uint32_t numResults = data["numResults"].get<uint32_t>();
            searchresult_.hasMore = page * pagesize <= numResults;
            searchresult_.videoCount = numResults;
        }

        std::tuple<int, SearchResultPtr> SearchVideo(const std::wstring& keyword, uint32_t page) {
            auto params = nlohmann::json{
                {"keyword", biliapi::util::ws2s(keyword)},
                {"search_type", "video"},
                {"page", page}
            };
            return GetInfo<SearchResult>("https://api.bilibili.com/x/web-interface/wbi/search/type", params, biliapi::wbi::Get);
        }
    }

    namespace util {
        std::string Json2UrlEncode(const nlohmann::json &Json) {
            std::string encode_str;
            for (const auto &[key, value]: Json.items()) {
                encode_str.append(key).append("=").append(cpr::util::urlEncode(value.is_string() ? value.get<std::string>() : to_string(value))).append("&");
            }

            // remove the last '&'
            encode_str.resize(encode_str.size() - 1, '\0');
            return encode_str;
        }

        std::string GetMd5Hex(const std::string &Input_str) {
            CryptoPP::Weak1::MD5 hash;
            std::string md5_hex;

            CryptoPP::StringSource ss(Input_str, true,
                new CryptoPP::HashFilter(hash,
                    new CryptoPP::HexEncoder(
                        new CryptoPP::StringSink(md5_hex)
                    )
                )
            );

            std::ranges::for_each(md5_hex, [](char &x) { x = static_cast<char>(std::tolower(static_cast<unsigned char>(x))); });
            return md5_hex;
        }

        std::string RemoveKeywordTag(const std::string& input) {
            std::string result = input;
            std::string start_tag = "<em class=\"keyword\">";
            std::string end_tag = "</em>";
            
            size_t start_pos = result.find(start_tag);
            if (start_pos != std::string::npos) {
                result.erase(start_pos, start_tag.length());
            }
            
            size_t end_pos = result.find(end_tag);
            if (end_pos != std::string::npos) {
                result.erase(end_pos, end_tag.length());
            }
            
            return result;
        }

        std::wstring s2ws(const std::string& str) {
            int size_needed = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), NULL, 0);
            std::wstring wstrTo(size_needed, 0);
            MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), &wstrTo[0], size_needed);
            return wstrTo;
        }

        std::string ws2s(const std::wstring& wstr) {
            int size_needed = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), NULL, 0, NULL, NULL);
            std::string strTo(size_needed, 0);
            WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
            return strTo;
        }
    }
}
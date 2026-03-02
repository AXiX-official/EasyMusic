#include "biliapi.h"
#include "http_client.h"
#include "winhttp_client.h"

namespace biliapi {
    namespace impl {
        namespace util {
            static std::string ToHex(unsigned char c) {
                std::ostringstream oss;
                oss << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << static_cast<int>(c);
                return oss.str();
            }

            static std::string urlEncode(const std::string &value) {
                std::ostringstream oss;
                for (char c : value) {
                    if (isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || c == '.' || c == '~') {
                        oss << c;
                    } else if (c == ' ') {
                        oss << '+';
                    } else {
                        oss << '%' << ToHex(static_cast<unsigned char>(c));
                    }
                }
                return oss.str();
            }

            static std::string Json2UrlEncode(const nlohmann::json &Json) {
                std::string encode_str;
                for (const auto &[key, value]: Json.items()) {
                    encode_str.append(key).append("=").append(urlEncode(value.is_string() ? value.get<std::string>() : to_string(value))).append("&");
                }

                // remove the last '&'
                encode_str.resize(encode_str.size() - 1, '\0');
                return encode_str;
            }

            static std::string GetMd5Hex(const std::string &input_str) {
                HCRYPTPROV hProv = 0;
                HCRYPTHASH hHash = 0;
                BYTE hash[16];
                DWORD hash_len = 16;
                std::ostringstream oss;

                // Initialize the cryptographic provider
                if (!CryptAcquireContext(&hProv, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) {
                    throw std::runtime_error("CryptAcquireContext failed");
                }

                // Create the hash object
                if (!CryptCreateHash(hProv, CALG_MD5, 0, 0, &hHash)) {
                    CryptReleaseContext(hProv, 0);
                    throw std::runtime_error("CryptCreateHash failed");
                }

                // Hash the input string
                if (!CryptHashData(hHash, reinterpret_cast<const BYTE*>(input_str.c_str()), input_str.length(), 0)) {
                    CryptDestroyHash(hHash);
                    CryptReleaseContext(hProv, 0);
                    throw std::runtime_error("CryptHashData failed");
                }

                // Get the hash value
                if (!CryptGetHashParam(hHash, HP_HASHVAL, hash, &hash_len, 0)) {
                    CryptDestroyHash(hHash);
                    CryptReleaseContext(hProv, 0);
                    throw std::runtime_error("CryptGetHashParam failed");
                }

                // Convert the hash value to a hexadecimal string
                for (DWORD i = 0; i < hash_len; ++i) {
                    oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
                }

                // Clean up
                CryptDestroyHash(hHash);
                CryptReleaseContext(hProv, 0);

                return oss.str();
            }

            static std::string RemoveKeywordTag(const std::string& input) {
                std::string result = input;
                std::string start_tag = "<em class=\"keyword\">";
                std::string end_tag = "</em>";
            
                size_t start_pos = 0;
                size_t end_pos = 0;
            
                // 循环查找成对的标签
                while ((start_pos = result.find(start_tag)) != std::string::npos) {
                    end_pos = result.find(end_tag, start_pos + start_tag.length());
                    if (end_pos != std::string::npos) {
                        // 移除成对的标签
                        result.erase(end_pos, end_tag.length());
                        result.erase(start_pos, start_tag.length());
                    } else {
                        // 如果找不到结束标签，退出循环
                        break;
                    }
                }
            
                return result;
            }
        }

        namespace wbi {
            static std::string buvid3;
            static std::string mixin_key;

            constexpr static std::array<uint8_t, 64> MIXIN_KEY_ENC_TAB_ = {
                46, 47, 18, 2, 53, 8, 23, 32, 15, 50, 10, 31, 58, 3, 45, 35,
                27, 43, 5, 49, 33, 9, 42, 19, 29, 28, 14, 39, 12, 38, 41, 13,
                37, 48, 7, 16, 24, 55, 40, 61, 26, 17, 0, 1, 60, 51, 30, 4,
                22, 25, 54, 21, 56, 59, 6, 63, 57, 62, 11, 36, 20, 34, 44, 52
            };

            static std::string Get_buvid3() {
                auto [code, data] = biliapi::Get("https://api.bilibili.com/x/frontend/finger/spi");
                if (code) {
                    // TODO: handle error
                    return "";
                }
                nlohmann::json json = nlohmann::json::parse(data);

                return json["data"]["b_3"];
            }

            static std::pair<std::string, std::string> Get_wbi_key() {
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

            static std::string Get_mixin_key(const std::string& img_key, const std::string& sub_key) {
                std::string raw_wbi_key_str = img_key + sub_key;
                std::string result;

                std::ranges::for_each(MIXIN_KEY_ENC_TAB_, [&result, &raw_wbi_key_str](const uint8_t x) {
                    result.push_back(raw_wbi_key_str.at(x));
                });

                return result.substr(0, 32);
            }

            static void InitWBI() {
                auto[img_key, sub_key] = Get_wbi_key();
                mixin_key = Get_mixin_key(img_key, sub_key);
                buvid3 = Get_buvid3();
            }

            static void Sign(nlohmann::json& Params) {
                Params["wts"] = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();

                const std::string encode_str = biliapi::impl::util::Json2UrlEncode(Params).append(mixin_key);
                Params["w_rid"] =  biliapi::impl::util::GetMd5Hex(encode_str);
            }

            static std::tuple<int, std::string> Get(const std::string& url,  nlohmann::json& params) {
                static std::unique_ptr<http_client::IHttpClient> httpClient;
                if (!httpClient) {
#ifdef BILIAPI_USE_WINHTTP
                    httpClient = std::make_unique<http_client::WinHttpClient>();
#else
                    httpClient = std::make_unique<http_client::CprHttpClient>();
#endif
                }

                const auto header = http_client::Header {
                    {"User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/129.0.0.0 Safari/537.36"},
                    {"Referer", "https://www.bilibili.com/"},
                    {"Cookie", "buvid3=" + buvid3}
                };
                Sign(params);            
                auto rep = httpClient->Get(
                    url + "?" + biliapi::impl::util::Json2UrlEncode(params),
                    header
                );
                return std::make_tuple(rep.error_code, rep.text);
            }
        }
    }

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

    void from_json(const nlohmann::json& j, DashAudioInfo& dashaudioinfo_){
        dashaudioinfo_.id = j["id"].get<uint32_t>();
        dashaudioinfo_.baseUrl = j["baseUrl"].get<std::string>();
        dashaudioinfo_.base_url = j["base_url"].get<std::string>();
        dashaudioinfo_.backupUrl = j["backupUrl"].get<std::vector<std::string>>();
        dashaudioinfo_.backup_url = j["backup_url"].get<std::vector<std::string>>();
        dashaudioinfo_.bandwidth = j["bandwidth"].get<uint32_t>();
        dashaudioinfo_.codecs = j["codecs"].get<std::string>();
    }

    void from_json(const nlohmann::json& j, DashInfo& dashinfo_){
        dashinfo_.code = j["code"].get<int>();
        auto data = j["data"];
        dashinfo_.timelength = data["timelength"].get<uint64_t>();
        dashinfo_.audioInfos = data["dash"]["audio"].get<DashAudioInfos>();
    }

    void from_json(const nlohmann::json& j, DurlInfo& durlinfo_) {
        durlinfo_.order = j["order"].get<uint32_t>();
        durlinfo_.length = j["length"].get<uint64_t>();
        durlinfo_.size = j["size"].get<uint64_t>();
        durlinfo_.url = j["url"].get<std::string>();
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

    void from_json(const nlohmann::json& j, MasterInfo& masterinfo_) {
        auto info = j["data"]["info"];
        masterinfo_.uid = info["uid"].get<uint64_t>();
        masterinfo_.uname = info["uname"].get<std::string>();
        masterinfo_.face = info["face"].get<std::string>();
        masterinfo_.desc = info["desc"].get<std::string>();
    }

    void from_json(const nlohmann::json& j, LiveRoomInfo& liveroominfo_) {
        liveroominfo_.code = j["code"].get<int>();
        auto data = j["data"];
        liveroominfo_.live_status = data["live_status"].get<int>();
        std::string url = data["url"].get<std::string>();
        //https://live.bilibili.com/5441
        // room_id = 5441
        liveroominfo_.room_id = std::stoull(url.substr(url.find_last_of('/') + 1));
        liveroominfo_.title = data["title"].get<std::string>();
        liveroominfo_.cover = data["cover"].get<std::string>();
    }

    void from_json(const nlohmann::json& j, LiveStreamInfo& livestreaminfo_) {
        livestreaminfo_.code = j["code"].get<int>();
        livestreaminfo_.url = j["data"]["durl"][0]["url"].get<std::string>();
    }

    void Init() {
        impl::wbi::InitWBI();
    }

    std::unique_ptr<http_client::IHttpClient> httpClient;

    std::tuple<int, std::string> Get(const std::string& url, nlohmann::json& params) {
        if (!httpClient) {
#ifdef BILIAPI_USE_WINHTTP
            httpClient = std::make_unique<http_client::WinHttpClient>();
#else
            httpClient = std::make_unique<http_client::CprHttpClient>();
#endif
        }

        http_client::Header header {
            {"User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/129.0.0.0 Safari/537.36"},
            {"Referer", "https://www.bilibili.com/"},
        };

        http_client::HttpResponse rep;
        if (params.empty()) {
            rep = httpClient->Get(url, header);
        } else {
            rep = httpClient->Get(url + "?" + biliapi::impl::util::Json2UrlEncode(params), header);
        }
        return std::make_tuple(rep.error_code, rep.text);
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
        auto [code, ret] = GetInfo<VideoInfo>("https://api.bilibili.com/x/player/wbi/playurl", params, biliapi::impl::wbi::Get);
        if (code) {
            // TODO: handle error
            return nullptr;
        }
        return ret;
    }

    std::pair<int, DashInfoPtr> GetDashInfo(const std::string& bvid, uint64_t cid) {
        auto params = nlohmann::json{
            {"bvid", bvid},
            {"cid", cid},
            {"fnval", 16}
        };
        auto [code, ret] = GetInfo<DashInfo>("https://api.bilibili.com/x/player/wbi/playurl", params, biliapi::impl::wbi::Get);
        if (code) {
            return {code, nullptr};
        }
        return {0, ret};
    }

    BasicVideoInfoPtr GetBasicVideoInfo(const std::string& bvid) {
        auto params = nlohmann::json{ {"bvid", bvid} };
        auto [code, ret] = GetInfo<BasicVideoInfo>("https://api.bilibili.com/x/web-interface/view", params, biliapi::impl::wbi::Get);
        if (code) {
            // TODO: handle error
            return nullptr;
        }
        return ret;
    }

    MasterInfoPtr GetMasterInfo(uint64_t uid) {
        auto params = nlohmann::json{ {"mid", uid} };
        auto [code, ret] = GetInfo<MasterInfo>("https://api.live.bilibili.com/live_user/v1/Master/info", params, Get);
        if (code) {
            // TODO: handle error
            return nullptr;
        }
        return ret;
    }

    LiveRoomInfoPtr GetLiveRoomInfo(uint64_t mid) {
        auto params = nlohmann::json{ {"mid", mid} };
        auto [code, ret] = GetInfo<LiveRoomInfo>("https://api.live.bilibili.com/room/v1/Room/getRoomInfoOld", params, Get);
        if (code) {
            // TODO: handle error
            return nullptr;
        }
        return ret;
    }

    LiveStreamInfoPtr GetLiveStreamInfo(uint64_t cid) {
        auto params = nlohmann::json{ {"cid", cid}, {"platform", "h5"} };
        auto [code, ret] = GetInfo<LiveStreamInfo>("https://api.live.bilibili.com/room/v1/Room/playUrl", params, Get);
        if (code) {
            // TODO: handle error
            return nullptr;
        }
        return ret;
    }


    namespace search {
        static void from_json(const nlohmann::json& j, Video& video_) {
            video_.title = biliapi::impl::util::RemoveKeywordTag(j["title"].get<std::string>());
            video_.aid = j["aid"].get<uint64_t>();
            video_.bvid = j["bvid"].get<std::string>();
            video_.author = j["author"].get<std::string>();
            video_.duration = j["duration"].get<std::string>();
            video_.play = j["play"].get<uint32_t>();
        }

        static void from_json(const nlohmann::json& j, SearchResult& searchresult_) {
            searchresult_.code = j["code"].get<int>();
            auto data = j["data"];
            searchresult_.videos = data["result"].get<Videos>();
            uint32_t page = data["page"].get<uint32_t>();
            uint32_t pagesize = data["pagesize"].get<uint32_t>();
            uint32_t numResults = data["numResults"].get<uint32_t>();
            searchresult_.hasMore = page * pagesize <= numResults;
            searchresult_.videoCount = numResults;
        }

        std::tuple<int, SearchResultPtr> SearchVideo(const std::string_view& keyword, uint32_t start_index, uint32_t page_size) {
            uint32_t satrt_page = start_index / DEFAULT_PAGE_SIZE + 1;
            uint32_t end_page = (start_index + page_size) / DEFAULT_PAGE_SIZE + 1;
            uint32_t start_offset = start_index % DEFAULT_PAGE_SIZE;
            uint32_t end_offset = (start_index + page_size) % DEFAULT_PAGE_SIZE;
            if (end_offset == 0) {
                end_offset = DEFAULT_PAGE_SIZE;
            }
            uint32_t total_page = end_page - satrt_page + 1;
            SearchResult result;
            for (uint32_t i = 0; i < total_page; ++i) {
                auto params = nlohmann::json{
                    {"keyword", keyword},
                    {"search_type", "video"},
                    {"page", satrt_page + i}
                };
                auto [code, ret] = GetInfo<SearchResult>("https://api.bilibili.com/x/web-interface/wbi/search/type", params, biliapi::impl::wbi::Get);
                if (code) {
                    return {code, nullptr};
                }
                result.code = ret->code;
                if (ret->code) {
                    return {0, std::make_shared<SearchResult>(result)};
                }
                result.hasMore = ret->hasMore;
                result.videoCount = ret->videoCount;
                if (result.videoCount < end_offset - start_offset) {
                    end_offset = result.videoCount;
                }
                std::move(ret->videos.begin() + start_offset, ret->videos.begin() + end_offset, std::back_inserter(result.videos));
            }
            return {0, std::make_shared<SearchResult>(result)};
        }
    }
}
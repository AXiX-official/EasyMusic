#pragma once

#include <array>
#include <codecvt>
#include <locale>
#include <windows.h>
#define CRYPTOPP_ENABLE_NAMESPACE_WEAK 1
#include <nlohmann/json.hpp>
#include <wincrypt.h>
#include "../winget.hpp"

namespace biliapi {

    struct VideoPage {
        uint64_t cid;
        uint32_t page;
        std::string part;
        uint32_t duration;
    };
    void from_json(const nlohmann::json& j, VideoPage& videopage_);

    struct VideoPagelistResult {
        int code;
        std::vector<VideoPage> data;
    };
    void from_json(const nlohmann::json& j, VideoPagelistResult& videopagelist_);

    /*struct DashAudioInfo {
        uint32_t id;
        std::string baseUrl;
        std::string base_url;
        std::vector<std::string> backupUrl;
        std::vector<std::string> backup_url;
        uint32_t bandwidth;
        std::string codecs;
    };
    using DashAudioInfos = std::vector<DashAudioInfo>;
    void from_json(const nlohmann::json& j, DashAudioInfo& dashaudioinfo_);

    struct DashInfo {
        int code;
        uint32_t duration;
        DashAudioInfos audioInfos;
    };
    using DashInfoPtr = std::shared_ptr<DashInfo>;
    void from_json(const nlohmann::json& j, DashInfo& dashinfo_);*/

    struct DurlInfo {
        uint32_t order;
        uint64_t length;
        uint64_t size;
        std::wstring url;
    };
    using DurlInfos = std::vector<DurlInfo>;
    void from_json(const nlohmann::json& j, DurlInfo& durlinfo_);

    struct VideoInfo {
        int code;
        uint64_t timelength;
        DurlInfos durlInfos;
    };
    using VideoInfoPtr = std::shared_ptr<VideoInfo>;
    void from_json(const nlohmann::json& j, VideoInfo& videoinfo_);

    struct Owner {
        uint64_t mid;
        std::string name;
        std::string face;
    };
    void from_json(const nlohmann::json& j, Owner& owner_);

    struct BasicVideoInfo {
        int code;
        std::string bvid;
        uint64_t aid;
        uint32_t videos;
        std::string pic;
        std::string title;
        std::string desc;
        Owner owner;
    };
    using BasicVideoInfoPtr = std::shared_ptr<BasicVideoInfo>;
    void from_json(const nlohmann::json& j, BasicVideoInfo& basicvideoinfo_);

    struct MasterInfo {
        uint64_t uid;
        std::string uname;
        std::string face;
        std::string desc;
    };
    using MasterInfoPtr = std::shared_ptr<MasterInfo>;
    void from_json(const nlohmann::json& j, MasterInfo& masterinfo_);

    struct LiveRoomInfo {
        int code;
        int live_status;
        uint64_t room_id;
        std::string title;
        std::string cover;

    };
    using LiveRoomInfoPtr = std::shared_ptr<LiveRoomInfo>;
    void from_json(const nlohmann::json& j, LiveRoomInfo& liveroominfo_);

    struct LiveStreamInfo {
        int code;
        std::string url;
    };
    using LiveStreamInfoPtr = std::shared_ptr<LiveStreamInfo>;
    void from_json(const nlohmann::json& j, LiveStreamInfo& livestreaminfo_);
    

    /**
     * @brief 初始化BiliAPI
     *
     * 用于获取鉴权需要的各种参数
     */
    void Init();

    inline auto nullParams = nlohmann::json{};

    /**
     * @brief GET请求
     *
     * 使用默认UA和Referer的无参数GET请求
     */
    std::tuple<int, std::string> Get(const std::string& url, nlohmann::json& params = nullParams);

    /**
     * @brief JSON解析
     *
     */
    template<typename T, typename Input>
    T parse(Input sv) {
        return nlohmann::json::parse(sv).template get<T>();
    }

    template<typename InfoType>
    std::tuple<int, std::shared_ptr<InfoType>> GetInfo(const std::string& baseUrl, nlohmann::json& params, std::function<std::tuple<int, std::string>(const std::string&, nlohmann::json&)> Get) {
        auto [code, data] = Get(baseUrl, params);
        if (code)
            return std::make_tuple<int, std::shared_ptr<InfoType>>((int)code, nullptr);
        auto info = parse<InfoType>(data);
        return std::make_tuple<int, std::shared_ptr<InfoType>>(0, std::make_shared<InfoType>(info));
    }

    /**
     * @brief 获取CID
     *
     * 从BV号获取CID
     */
    std::vector<uint64_t> GetCidListFromBvid(const std::string& bvid);

    /**
     * @brief 获取DashInfo
     *
     * 从BV号和CID获取DashInfo
     */
    //DashInfoPtr GetDashInfo(const std::string& bvid, uint64_t cid);
    VideoInfoPtr GetVideoInfo(const std::string& bvid, uint64_t cid);

    /**
     * @brief 获取基本视频信息
     *
     * 从BV号获取基本视频信息
     */
    BasicVideoInfoPtr GetBasicVideoInfo(const std::string& bvid);

    MasterInfoPtr GetMasterInfo(uint64_t uid);

    LiveRoomInfoPtr GetLiveRoomInfo(uint64_t mid);

    LiveStreamInfoPtr GetLiveStreamInfo(uint64_t cid);

    namespace wbi {
        inline std::string buvid3;
        inline std::string mixin_key;

        constexpr static std::array<uint8_t, 64> MIXIN_KEY_ENC_TAB_ = {
            46, 47, 18, 2, 53, 8, 23, 32, 15, 50, 10, 31, 58, 3, 45, 35,
            27, 43, 5, 49, 33, 9, 42, 19, 29, 28, 14, 39, 12, 38, 41, 13,
            37, 48, 7, 16, 24, 55, 40, 61, 26, 17, 0, 1, 60, 51, 30, 4,
            22, 25, 54, 21, 56, 59, 6, 63, 57, 62, 11, 36, 20, 34, 44, 52
        };

        /**
         * @brief 初始化WBI
         *
         * 内部函数
         */
        void InitWBI();

        /**
         * @brief 获取`img_key`和`sub_key`
         * 
         * 内部函数
         */
        std::pair<std::string, std::string> Get_wbi_key();

        /**
         * @brief 计算`mixin_key`
         * 
         * 内部函数
         */
        std::string Get_mixin_key(const std::string& img_key, const std::string& sub_key);

        /**
         * @brief 获取`buvid3`
         * 
         * 内部函数
         */
        std::string Get_buvid3();

        /**
         * @brief 为参数`Params`签名
         * 
         * 当请求的接口需要WBI鉴权的时候需要对`Params`签名
         */
        void Sign(nlohmann::json& Params);

        /**
         * @brief GET请求
         * 
         * 使用WBI鉴权的GET请求
         */
        std::tuple<int, std::string> Get(const std::string& url, nlohmann::json& params);
    }

    namespace search {
        struct Author {
			uint64_t mid;
			std::string name;
		};
        using Authors = std::vector<Author>;
		void from_json(const nlohmann::json& j, Author& author_);

        struct Video {
			std::string title;
			uint64_t aid;
            std::string bvid;
			Author author;
			std::string duration;
			uint32_t play;
		};
        using Videos = std::vector<Video>;
		void from_json(const nlohmann::json& j, Video& video_);

        struct SearchResult
		{
			Videos videos;
			bool hasMore;
			uint32_t videoCount;
			int code;
		};
        using SearchResultPtr = std::shared_ptr<SearchResult>;
		void from_json(const nlohmann::json& j, SearchResult& searchresult_);

        /**
         * @brief 搜索视频
         * 
         * @ref https://socialsisteryi.github.io/bilibili-API-collect/docs/search/search_request.html#%E5%88%86%E7%B1%BB%E6%90%9C%E7%B4%A2-web%E7%AB%AF
         */
        std::tuple<int, SearchResultPtr> SearchVideo(const std::wstring& keyword, uint32_t page = 1);
    }

    namespace util {
        std::string ToHex(unsigned char c);

        std::string urlEncode(const std::string &value);

        /**
         * @brief 从Json编码Url参数字符串
         * 
         * 假定Json非空
         */
        std::string Json2UrlEncode(const nlohmann::json &Json);

        /**
         * @brief 从字符串获取HEX格式的MD5
         */
        std::string GetMd5Hex(const std::string &Input_str);

        /**
         * @brief 从search API返回的文本中去除`<em class="keyword">`和`</em>`标签
         */
        std::string RemoveKeywordTag(const std::string& input);

        /**
         * @brief 将`std::string`转换为`std::wstring`
         */
        std::wstring s2ws(const std::string& str);

        /**
         * @brief 将`std::wstring`转换为`std::string`
         */
        std::string ws2s(const std::wstring& wstr);
    }
}
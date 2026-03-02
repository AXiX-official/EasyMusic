#pragma once

#include <array>
#include <windows.h>
#include <nlohmann/json.hpp>
#include <wincrypt.h>

#define BILIAPI_USE_WINHTTP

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

    struct DashAudioInfo {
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
        uint64_t timelength;
        DashAudioInfos audioInfos;
    };
    using DashInfoPtr = std::shared_ptr<DashInfo>;
    void from_json(const nlohmann::json& j, DashInfo& dashinfo_);

    struct DurlInfo {
        uint32_t order;
        uint64_t length;
        uint64_t size;
        std::string url;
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

    template<typename T>
    concept ParsableFromJson = requires(T t, const std::string& data) {
        { parse<T>(data) } -> std::convertible_to<T>;
    };

    template<ParsableFromJson InfoType>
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

    std::pair<int, DashInfoPtr> GetDashInfo(const std::string& bvid, uint64_t cid);

    /**
     * @brief 获取基本视频信息
     *
     * 从BV号获取基本视频信息
     */
    BasicVideoInfoPtr GetBasicVideoInfo(const std::string& bvid);

    MasterInfoPtr GetMasterInfo(uint64_t uid);

    LiveRoomInfoPtr GetLiveRoomInfo(uint64_t mid);

    LiveStreamInfoPtr GetLiveStreamInfo(uint64_t cid);

    namespace search {
        static constexpr uint32_t DEFAULT_PAGE_SIZE = 20;

        struct Video {
			std::string title;
			uint64_t aid;
            std::string bvid;
			std::string author;
			std::string duration;
			uint32_t play;
		};
        using Videos = std::vector<Video>;

        struct SearchResult
		{
            int code;
			Videos videos;
			bool hasMore;
			uint32_t videoCount;
		};
        using SearchResultPtr = std::shared_ptr<SearchResult>;

        std::tuple<int, SearchResultPtr> SearchVideo(const std::string_view& keyword, uint32_t start_index = 0, uint32_t page_size = 12);
    }
}
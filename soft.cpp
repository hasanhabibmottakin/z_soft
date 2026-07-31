#include <string>
#include <regex>
#include <curl/curl.h>
#include <fstream>
#include <cstdlib>
#include <iostream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

size_t WriteCallback(void* contents, size_t size, size_t nmemb, std::string* userp) {
    userp->append((char*)contents, size * nmemb);
    return size * nmemb;
}

int main() {
    const char* v1_ptr = std::getenv("X9_FDSF");
    const char* v2_ptr = std::getenv("P_KLJDF");
    const char* v3_ptr = std::getenv("Q_ZXCVB");

    if (!v1_ptr || !v2_ptr || !v3_ptr) return 1; 

    std::string val1 = v1_ptr;
    std::string val2 = v2_ptr;
    std::string val3 = v3_ptr;

    CURL* curl = curl_easy_init();
    if (!curl) return 2;

    std::string res1;
    curl_easy_setopt(curl, CURLOPT_URL, val1.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &res1);
    curl_easy_perform(curl);

    std::string mpd = "";
    try {
        auto data = json::parse(res1);
        mpd = data["response"]["mpd"]["result"].get<std::string>();
    } catch (...) {
        return 3;
    }

    mpd = std::regex_replace(mpd, std::regex("minrate=\\d+&maxrate=\\d+&?"), "");
    mpd = std::regex_replace(mpd, std::regex("jiotvbpkmob\\.cdn\\.jio\\.com"), "jiotvmblive.cdn.jio.com");

    std::string head_res;
    curl_easy_setopt(curl, CURLOPT_URL, mpd.c_str());
    curl_easy_setopt(curl, CURLOPT_PROXY, val2.c_str());
    curl_easy_setopt(curl, CURLOPT_PROXYUSERPWD, val3.c_str());
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_HEADERDATA, &head_res);
    
    std::string dummy;
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &dummy);
    curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    std::smatch match;
    std::regex cookie_regex("__hdnea__=([^;\\r\\n]+)");
    std::string c_val = "";

    if (std::regex_search(head_res, match, cookie_regex)) {
        c_val = "__hdnea__=" + match[1].str();
    }

    if (!c_val.empty()) {
        json out;
        out["cookie"] = c_val;
        std::ofstream file("cookie_cache.json");
        file << out.dump(4);
        file.close();
        return 0;
    } 
    
    std::cerr << "\n[DEBUG] Header Response:\n" << head_res << "\n" << std::endl;
    return 4;
}

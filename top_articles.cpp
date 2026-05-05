#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <cstdio>

static std::string httpGet(const std::string &url) {
    std::string cmd = "curl -s \"" + url + "\"";
    FILE *pipe = popen(cmd.c_str(), "r");
    if (!pipe) throw std::runtime_error("popen failed");
    std::string result;
    char buf[4096];
    while (fgets(buf, sizeof(buf), pipe))
        result += buf;
    pclose(pipe);
    return result;
}

static std::string jsonStringValue(const std::string &json, const std::string &key) {
    std::string search = "\"" + key + "\"";
    auto k = json.find(search);
    if (k == std::string::npos) return "";
    auto colon = json.find(':', k + search.size());
    if (colon == std::string::npos) return "";
    auto q1 = json.find('"', colon + 1);
    if (q1 == std::string::npos) return "";
    auto q2 = json.find('"', q1 + 1);
    if (q2 == std::string::npos) return "";
    return json.substr(q1 + 1, q2 - q1 - 1);
}

static int jsonIntValue(const std::string &json, const std::string &key, int def = 0) {
    std::string search = "\"" + key + "\"";
    auto k = json.find(search);
    if (k == std::string::npos) return def;
    auto colon = json.find(':', k + search.size());
    if (colon == std::string::npos) return def;
    size_t i = colon + 1;
    while (i < json.size() && (json[i] == ' ' || json[i] == '\t')) i++;
    if (i >= json.size() || json[i] == 'n') return def;
    bool neg = (json[i] == '-');
    if (neg) i++;
    int val = 0;
    while (i < json.size() && isdigit((unsigned char)json[i]))
        val = val * 10 + (json[i++] - '0');
    return neg ? -val : val;
}

static bool jsonKeyIsNull(const std::string &json, const std::string &key) {
    std::string search = "\"" + key + "\"";
    auto k = json.find(search);
    if (k == std::string::npos) return true;
    auto colon = json.find(':', k + search.size());
    if (colon == std::string::npos) return true;
    size_t i = colon + 1;
    while (i < json.size() && (json[i] == ' ' || json[i] == '\t')) i++;
    return json.substr(i, 4) == "null";
}

static std::vector<std::string> splitObjects(const std::string &arrayStr) {
    std::vector<std::string> objects;
    int depth = 0;
    size_t start = std::string::npos;
    for (size_t i = 0; i < arrayStr.size(); i++) {
        if (arrayStr[i] == '{') {
            if (depth == 0) start = i;
            depth++;
        } else if (arrayStr[i] == '}') {
            depth--;
            if (depth == 0 && start != std::string::npos) {
                objects.push_back(arrayStr.substr(start, i - start + 1));
                start = std::string::npos;
            }
        }
    }
    return objects;
}

static std::string extractDataArray(const std::string &json) {
    auto pos = json.find("\"data\"");
    if (pos == std::string::npos) return "";
    auto bracket = json.find('[', pos);
    if (bracket == std::string::npos) return "";
    int depth = 0;
    for (size_t i = bracket; i < json.size(); i++) {
        if (json[i] == '[') depth++;
        else if (json[i] == ']') {
            depth--;
            if (depth == 0) return json.substr(bracket, i - bracket + 1);
        }
    }
    return "";
}

struct Article {
    std::string name;
    int         num_comments;
};

std::vector<std::string> topArticles(int limit) {
    const std::string BASE_URL = "https://jsonmock.hackerrank.com/api/articles?page=";

    std::vector<Article> articles;

    auto processPage = [&](const std::string &body) {
        std::string dataArr = extractDataArray(body);
        for (const auto &obj : splitObjects(dataArr)) {
            std::string name;
            if (!jsonKeyIsNull(obj, "title"))
                name = jsonStringValue(obj, "title");
            if (name.empty() && !jsonKeyIsNull(obj, "story_title"))
                name = jsonStringValue(obj, "story_title");
            if (name.empty()) continue;

            int comments = jsonKeyIsNull(obj, "num_comments")
                           ? 0 : jsonIntValue(obj, "num_comments", 0);
            articles.push_back({name, comments});
        }
    };

    std::string firstBody = httpGet(BASE_URL + "1");
    int totalPages = jsonIntValue(firstBody, "total_pages", 1);
    processPage(firstBody);

    for (int page = 2; page <= totalPages; ++page)
        processPage(httpGet(BASE_URL + std::to_string(page)));

    std::sort(articles.begin(), articles.end(),
        [](const Article &a, const Article &b) {
            if (a.num_comments != b.num_comments)
                return a.num_comments > b.num_comments;
            return a.name > b.name;
        });

    std::vector<std::string> result;
    int take = std::min(limit, (int)articles.size());
    result.reserve(take);
    for (int i = 0; i < take; i++)
        result.push_back(articles[i].name);

    return result;
}

int main() {
    try {
        int limit = 2;
        std::cout << "Fetching top " << limit << " articles...\n\n";
        auto results = topArticles(limit);
        for (size_t i = 0; i < results.size(); i++)
            std::cout << (i + 1) << ". " << results[i] << "\n";
    } catch (const std::exception &ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
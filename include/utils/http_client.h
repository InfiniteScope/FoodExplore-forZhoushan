// FoodExplorer - 高德 API HTTP 客户端
// 使用 Windows WinHTTP API（无外部依赖）

#pragma once
#include <string>
#include <vector>

namespace http {

struct HttpResponse {
    int statusCode = 0;
    std::string body;
    bool success = false;
};

// 发送 HTTP GET 请求
HttpResponse Get(const std::string& url);

// 发送带查询参数的 HTTP GET 请求
HttpResponse Get(const std::string& baseUrl, const std::vector<std::pair<std::string, std::string>>& params);

} // namespace http

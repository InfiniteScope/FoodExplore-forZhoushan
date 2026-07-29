// FoodExplorer - 使用 WinHTTP 实现的 HTTP 客户端

#include "utils/http_client.h"
#include <windows.h>
#include <winhttp.h>
#include <sstream>
#include <stdexcept>
#include <string>

#pragma comment(lib, "winhttp.lib")

namespace http {

// 将 UTF-8 字符串转换为宽字符串
static std::wstring ToWide(const std::string& str) {
    if (str.empty()) return L"";
    int len = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.length(), NULL, 0);
    std::wstring result(len, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.length(), &result[0], len);
    return result;
}

static std::string ReadResponse(HINTERNET hRequest) {
    std::string result;
    char buffer[4096];
    DWORD bytesRead = 0;
    
    while (WinHttpReadData(hRequest, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) {
        result.append(buffer, bytesRead);
    }
    
    return result;
}

HttpResponse Get(const std::string& url) {
    HttpResponse response;
    
    // 将 URL 转换为宽字符串
    std::wstring wideUrl = ToWide(url);
    
    // 解析 URL
    URL_COMPONENTS urlComp;
    ZeroMemory(&urlComp, sizeof(urlComp));
    urlComp.dwStructSize = sizeof(urlComp);
    urlComp.dwSchemeLength = (DWORD)-1;
    urlComp.dwHostNameLength = (DWORD)-1;
    urlComp.dwUrlPathLength = (DWORD)-1;
    urlComp.dwExtraInfoLength = (DWORD)-1;
    
    if (!WinHttpCrackUrl(wideUrl.c_str(), (DWORD)wideUrl.length(), 0, &urlComp)) {
        response.success = false;
        return response;
    }
    
    std::wstring scheme(urlComp.lpszScheme, urlComp.dwSchemeLength);
    std::wstring host(urlComp.lpszHostName, urlComp.dwHostNameLength);
    std::wstring path(urlComp.lpszUrlPath, urlComp.dwUrlPathLength);
    std::wstring extraInfo(urlComp.lpszExtraInfo, urlComp.dwExtraInfoLength);
    
    INTERNET_PORT port = urlComp.nPort;
    if (port == 0) {
        port = (scheme == L"https") ? INTERNET_DEFAULT_HTTPS_PORT : INTERNET_DEFAULT_HTTP_PORT;
    }
    
    // 打开会话
    HINTERNET hSession = WinHttpOpen(L"FoodExplorer/1.0",
                                      WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                      WINHTTP_NO_PROXY_NAME,
                                      WINHTTP_NO_PROXY_BYPASS,
                                      0);
    if (!hSession) {
        response.success = false;
        return response;
    }
    
    // 连接到服务器
    HINTERNET hConnect = WinHttpConnect(hSession,
                                         host.c_str(),
                                         port,
                                         0);
    if (!hConnect) {
        WinHttpCloseHandle(hSession);
        response.success = false;
        return response;
    }
    
    // 打开请求
    DWORD flags = (scheme == L"https") ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET hRequest = WinHttpOpenRequest(hConnect,
                                             L"GET",
                                             (path + extraInfo).c_str(),
                                             NULL,
                                             WINHTTP_NO_REFERER,
                                             WINHTTP_DEFAULT_ACCEPT_TYPES,
                                             flags);
    if (!hRequest) {
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        response.success = false;
        return response;
    }
    
    // 设置超时
    DWORD timeout = 10000; // 10 秒
    WinHttpSetOption(hRequest, WINHTTP_OPTION_CONNECT_TIMEOUT, &timeout, sizeof(timeout));
    WinHttpSetOption(hRequest, WINHTTP_OPTION_SEND_TIMEOUT, &timeout, sizeof(timeout));
    WinHttpSetOption(hRequest, WINHTTP_OPTION_RECEIVE_TIMEOUT, &timeout, sizeof(timeout));
    
    // 发送请求
    BOOL sent = WinHttpSendRequest(hRequest,
                                    WINHTTP_NO_ADDITIONAL_HEADERS,
                                    0,
                                    WINHTTP_NO_REQUEST_DATA,
                                    0,
                                    0,
                                    0);
    
    if (sent) {
        sent = WinHttpReceiveResponse(hRequest, NULL);
    }
    
    if (sent) {
        // 获取状态码
        DWORD statusCode = 0;
        DWORD statusCodeSize = sizeof(statusCode);
        WinHttpQueryHeaders(hRequest,
                           WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                           WINHTTP_HEADER_NAME_BY_INDEX,
                           &statusCode,
                           &statusCodeSize,
                           WINHTTP_NO_HEADER_INDEX);
        
        response.statusCode = (int)statusCode;
        response.body = ReadResponse(hRequest);
        response.success = (statusCode >= 200 && statusCode < 300);
    } else {
        response.success = false;
    }
    
    // 清理
    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    
    return response;
}

HttpResponse Get(const std::string& baseUrl, const std::vector<std::pair<std::string, std::string>>& params) {
    std::ostringstream urlStream;
    urlStream << baseUrl;
    
    bool first = true;
    for (const auto& param : params) {
        urlStream << (first ? "?" : "&");
        urlStream << param.first << "=" << param.second;
        first = false;
    }
    
    return Get(urlStream.str());
}

} // namespace http

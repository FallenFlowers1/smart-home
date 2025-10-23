#include "Email.h"
#include <regex>
#include <string.h> // For memcpy

using namespace std;

// Helper struct to pass data to the read callback
struct UploadContext {
    const string *payload;
    size_t pos;
};

// Read callback function for libcurl
static size_t payload_source(void *ptr, size_t size, size_t nmemb, void *userp) {
    auto *ctx = (struct UploadContext *)userp;
    if ((size == 0) || (nmemb == 0) || ((size*nmemb) < 1) || (ctx->pos >= ctx->payload->length())) {
        return 0;
    }

    size_t len = ctx->payload->length() - ctx->pos;
    if (len > size * nmemb) {
        len = size * nmemb;
    }

    memcpy(ptr, ctx->payload->c_str() + ctx->pos, len);
    ctx->pos += len;

    return len;
}

bool EmailUtil::isValidEmailFormat(const string &email)
{
    regex pattern(R"(^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}$)");
    return regex_match(email,pattern);
}

bool EmailUtil::sendVerificationCode(const string &email)
{
    VerificationCodeManager manager;
    string code = manager.generateCode(6);
    string subject = "邮箱验证码";
    string body = "您的验证码是：" + code;
    CURL *curl = curl_easy_init();
    if (!curl) return false;

    // 启用详细日志，方便调试
    curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);

    struct curl_slist *recipients = nullptr;
    // 使用 SMTPS 协议和 465 端口，这是标准的 SSL 加密方式
    curl_easy_setopt(curl, CURLOPT_URL, "smtps://smtp.qq.com:465");
    curl_easy_setopt(curl, CURLOPT_USE_SSL, CURLUSESSL_ALL); // 强制使用 SSL

    // 强制使用 AUTH LOGIN 认证方式
    curl_easy_setopt(curl, CURLOPT_LOGIN_OPTIONS, "AUTH=LOGIN");

    curl_easy_setopt(curl, CURLOPT_MAIL_FROM, "<715783225@qq.com>");
    recipients = curl_slist_append(recipients, ("<" + email + ">").c_str());
    curl_easy_setopt(curl, CURLOPT_MAIL_RCPT, recipients);

    string payload = "To: " + email + "\r\n"
                     "From: 715783225@qq.com\r\n"
                     "Subject: " + subject + "\r\n"
                     "\r\n"
                     + body + "\r\n";

    // Setup context for the read callback
    UploadContext upload_ctx = { &payload, 0 };

    // Set the read callback function and data
    curl_easy_setopt(curl, CURLOPT_READFUNCTION, payload_source);
    curl_easy_setopt(curl, CURLOPT_READDATA, &upload_ctx);
    curl_easy_setopt(curl, CURLOPT_UPLOAD, 1L);

    curl_easy_setopt(curl, CURLOPT_USERNAME, "715783225@qq.com");
    curl_easy_setopt(curl, CURLOPT_PASSWORD, "aqjndpmvwyvubcaf");
    curl_easy_setopt(curl, CURLOPT_USE_SSL, CURLUSESSL_ALL);

    CURLcode res = curl_easy_perform(curl);
    curl_slist_free_all(recipients);
    curl_easy_cleanup(curl);

    // ������֤��
    manager.saveCode(email, code);
    if (res != CURLE_OK) {
    printf("curl error: %s\n", curl_easy_strerror(res));
}
    return res == CURLE_OK;
}

bool EmailUtil::isEmailExist(const string &email)
{
    return sendVerificationCode(email);
    
}

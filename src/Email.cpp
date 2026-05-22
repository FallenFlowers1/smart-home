#include "Email.h"
#include "Config.h"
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
    
    // 从配置文件读取SMTP服务器配置
    string smtp_url = "smtps://" + Config::EMAIL_SMTP_SERVER + ":" + std::to_string(Config::EMAIL_SMTP_PORT);
    curl_easy_setopt(curl, CURLOPT_URL, smtp_url.c_str());
    curl_easy_setopt(curl, CURLOPT_USE_SSL, CURLUSESSL_ALL); // 强制使用 SSL

    // QQ邮箱推荐使用 AUTH LOGIN 认证方式
    curl_easy_setopt(curl, CURLOPT_LOGIN_OPTIONS, "AUTH=LOGIN");

    string from_addr = "<" + Config::EMAIL_USERNAME + ">";
    curl_easy_setopt(curl, CURLOPT_MAIL_FROM, from_addr.c_str());
    recipients = curl_slist_append(recipients, ("<" + email + ">").c_str());
    curl_easy_setopt(curl, CURLOPT_MAIL_RCPT, recipients);

    string payload = "To: " + email + "\r\n"
                     "From: " + Config::EMAIL_FROM_NAME + " <" + Config::EMAIL_USERNAME + ">\r\n"
                     "Subject: " + subject + "\r\n"
                     "\r\n"
                     + body + "\r\n";

    // Setup context for the read callback
    UploadContext upload_ctx = { &payload, 0 };

    // Set the read callback function and data
    curl_easy_setopt(curl, CURLOPT_READFUNCTION, payload_source);
    curl_easy_setopt(curl, CURLOPT_READDATA, &upload_ctx);
    curl_easy_setopt(curl, CURLOPT_UPLOAD, 1L);

    // 从配置文件读取邮箱账号和授权码
    curl_easy_setopt(curl, CURLOPT_USERNAME, Config::EMAIL_USERNAME.c_str());
    curl_easy_setopt(curl, CURLOPT_PASSWORD, Config::EMAIL_PASSWORD.c_str());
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

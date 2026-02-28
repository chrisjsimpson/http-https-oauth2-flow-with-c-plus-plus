#define CPPHTTPLIB_OPENSSL_SUPPORT
#include <httplib.h>

int main(void) {
    // Create http server to listen for Authorization Code
    // We use a web broswer to get this code to save us having to drive FIDO2
    // driver implementation logic cross platform, and simply ask the browser to
    // send the resulting token back to us.
    httplib::Server svr;

    // Request error logging
    svr.set_error_logger([](const httplib::Error& err, const httplib::Request* req) {
        std::cerr << httplib::to_string(err) << " while processing request";
        if (req) {
            std::cerr << ", client: " << req->get_header_value("X-Forwarded-For")
                      << ", request: '" << req->method << " " << req->path << " " << req->version << "'"
                      << ", host: " << req->get_header_value("Host");
        }
        std::cerr << std::endl;
    });

    // Request Access logging
    svr.set_logger([](const httplib::Request& req, const httplib::Response& res) {
        std::cout << req.method << " " << req.path << " -> " << res.status << std::endl;
    });

    svr.set_exception_handler([](const auto& req, auto& res, std::exception_ptr ep) {
    auto fmt = "<h1>Error 500</h1><p>%s</p>";
    char buf[BUFSIZ];
    try {
        std::rethrow_exception(ep);
    } catch (std::exception &e) {
        snprintf(buf, sizeof(buf), fmt, e.what());
    } catch (...) { // See the following NOTE
        snprintf(buf, sizeof(buf), fmt, "Unknown Exception");
    }
    res.set_content(buf, "text/html");
    res.status = httplib::StatusCode::InternalServerError_500;
    });

    svr.set_error_handler([](const auto& req, auto& res) {
        auto fmt = "<p>Error Status: <span style='color:red;'>%d</span></p>";
        char buf[BUFSIZ];
        snprintf(buf, sizeof(buf), fmt, res.status);
        res.set_content(buf, "text/html");
    });

    svr.Get("/callback", [](const httplib::Request &req, httplib::Response &res) {
        if (req.has_param("code")) {
            auto code = req.get_param_value("code");
            std::cout << "Received authorization code: " << code << std::endl;
            res.set_content("Successfully received authorization code. You may close this window.", "text/plain");
        } else {
            res.status = 400;
            res.set_content("Error: No 'code' parameter found in request.", "text/plain");
            std::cerr << "Error: No 'code' parameter in /callback request" << std::endl;
        }
    });


    // Client id is pDe4eelof55o1b4Z9nWeyrT7JLcKqnvp2KPypqth
    // Example url this app should send the user to in their web browser:
    // (Where 127.0.0.1:9443 is the identity provider, such as Authentik/Keycloak/whichever)
    // https://127.0.0.1:9443/application/o/authorize/?client_id=pDe4eelof55o1b4Z9nWeyrT7JLcKqnvp2KPypqth&response_type=code&redirect_uri=http://127.0.0.1:8081/callback&scope=openid%20profile%20email
    // The 'code' we get back from that (in the form of another url) is not a 
    // token, it's a one-time use claim ticket. 
    // Next, with that code, a 'post' has to happen to the 
    // /application/o/token/ endpoint with the 
    // - grant_type=authorization_code
    // - code=<the-code-recieved-from-the-authorize-endpoint>
    // - redirect_uri (Back to our application)
    // See https://datatracker.ietf.org/doc/html/rfc6749#section-4.1.3
    svr.listen("0.0.0.0", 8081);
}

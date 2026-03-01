#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
#endif

#define CPPHTTPLIB_OPENSSL_SUPPORT

#include <httplib.h>
#include <json.hpp>
using json = nlohmann::json;


int main(void) {
    // Create http server to listen for Authorization Code
    // We use a web broswer to get this code to save us having to drive FIDO2
    // driver implementation logic cross platform, and simply ask the browser to
    // send the resulting token back to us.
    const char* client_id = "pDe4eelof55o1b4Z9nWeyrT7JLcKqnvp2KPypqth";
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
    std::cerr << "Exception while processing request" << std::endl;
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
        std::cerr << "Error Status: " << res.status << std::endl;
        auto fmt = "<p>Error Status: <span style='color:red;'>%d</span></p>";
        char buf[BUFSIZ];
        snprintf(buf, sizeof(buf), fmt, res.status);
        res.set_content(buf, "text/html");
    });

    // Login flow start
    svr.Get("/login", [](const httplib::Request &, httplib::Response &res) {
        // If using Authentik, remember to set "offline_access" config in the
        // Provider->edit->Advanced protocol settings -> Scopes, and add 'offline_access'
        // to the 'Selected Scopes' list. Otherwise, a refresh_token will not be included
        // in the response from the token endpoint, even if you ask for offline_access
        // in your `scope=` request to the /token endpoint
        res.set_header("Location", "https://127.0.0.1:9443/application/o/authorize/?client_id=pDe4eelof55o1b4Z9nWeyrT7JLcKqnvp2KPypqth&response_type=code&redirect_uri=http://127.0.0.1:8081/callback&scope=openid%20profile%20email%20offline_access");
        res.status = httplib::StatusCode::Found_302;    });

    svr.Get("/callback", [&](const httplib::Request &req, httplib::Response &res) {
        if (req.has_param("code")) {
            auto code = req.get_param_value("code");
            std::cout << "Received authorization code: " << code << std::endl;

            // Perform POST to make Access Token Request
            // https://datatracker.ietf.org/doc/html/rfc6749#section-4.1.3

            // Client (for making requests to the identity provider)
            std::cout << "The curl command would be: curl -X POST https://127.0.0.1:9443/application/o/token/ -d 'grant_type=authorization_code&code=" << code << "&redirect_uri=http://127.0.0.1:8081/callback&client_id=" << client_id << "' -H 'Content-Type: application/x-www-form-urlencoded'" << std::endl;
            httplib::Client cli("https://127.0.0.1:9443");
            // Disable cert validation
            cli.enable_server_certificate_verification(false);
            auto token_res = cli.Post("/application/o/token/", "grant_type=authorization_code&code=" + code + "&redirect_uri=http://127.0.0.1:8081/callback" + "&client_id=" + client_id, "application/x-www-form-urlencoded");
            std::cout << "Access Token Request POST attempting" << std::endl;

            if (!token_res) {
                const auto err = token_res.error();
                switch (err) {
                    case httplib::Error::SSLConnection:
                    std::cout << "SSL connection failed, SSL error: "
                                << token_res.ssl_error() << std::endl;
                    break;

                    case httplib::Error::SSLLoadingCerts:
                    std::cout << "SSL cert loading failed, backend error: "
                                << std::hex << token_res.ssl_backend_error() << std::endl;
                    break;

                    case httplib::Error::SSLServerVerification:
                    std::cout << "SSL verification failed, verify error: "
                                << token_res.ssl_backend_error() << std::endl;
                    break;

                    case httplib::Error::SSLServerHostnameVerification:
                    std::cout << "SSL hostname verification failed, verify error: "
                                << token_res.ssl_backend_error() << std::endl;
                    break;

                    default:
                    std::cout << "HTTP error: " << httplib::to_string(err) << std::endl;
                }
            } else {
                std::cout << "Access Token Request POST was OK. Status code: " << token_res->status << std::endl;
                if (token_res->status == httplib::StatusCode::OK_200) {
                    std::cout << token_res->body << std::endl;
                    // Parse as json
                    json data = json::parse(token_res->body);
                    auto access_token = data["access_token"];
                    auto refresh_token = data["refresh_token"];
                    auto id_token = data["id_token"];
                    auto expires_in = data["expires_in"];
                    auto token_type = data["token_type"];
                    auto scope = data["scope"];
                    // Print access token
                    std::cout << "access_token: " << access_token << std::endl;
                    std::cout << "refresh_token: " << refresh_token << std::endl;
                    std::cout << "id_token: " << id_token << std::endl;
                    std::cout << "expires_in: " << expires_in << std::endl;
                    std::cout << "token_type: " << token_type << std::endl;
                    std::cout << "scope: " << scope << std::endl;
                }
            }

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
    std::cout << "Starting server on 0.0.0.0:8081..." << std::endl;
    bool result = svr.listen("0.0.0.0", 8081);
    if (!result) {
        std::cerr << "Failed to start server!" << std::endl;
    }
}

// Test-only loopback receive helper; included after imports and local aliases.
enum class Route {
    Numeric,
    Resolved,
    WrongIdentity
};

auto receive(std::string reply, const std::filesystem::path& certificate,
    Route route = Route::Numeric) -> std::optional<http::Result>
{
    std::optional<http::Result> result;
    std::size_t calls{};
    Fixture server{std::move(reply), certificate};
    if (!server.good) {
        return {};
    }
    transport::HttpsOrigin origin{.address = route == Route::Resolved ? "" : "127.0.0.1",
        .hostname = route == Route::WrongIdentity ? "wrong.invalid" : "localhost",
        .port = server.port(),
        .caFile = server.publicCertificate.string()};
    auto client = route == Route::Resolved ? transport::HttpsHttpTransport::createResolved(std::move(origin))
                                           : transport::HttpsHttpTransport::create(std::move(origin));
    auto request = http::Request::create(http::Method::Get, "/premium-data", {}, "",
        {.deadline = Clock::now() + std::chrono::seconds{5}, .replyLimit = 16 * 1024}, Clock::now());
    if (!client || !request ||
        !(*client)->submit(std::move(*request),
            [&](http::Result value) noexcept {
                ++calls;
                result.emplace(std::move(value));
            }) ||
        calls != 0) {
        return {};
    }
    const auto end = Clock::now() + std::chrono::seconds{3};
    while (Clock::now() < end && calls == 0) {
        (*client)->poll();
        server.poll();
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    (*client)->poll();
    if (calls != 1 || !(*client)->idle() || !result) {
        return {};
    }
    if (route == Route::WrongIdentity) {
        if (server.read) {
            return {};
        }
    } else if (!server.read || server.request.get().method() != boost::beast::http::verb::get ||
               server.request.get().target() != "/premium-data" || !server.request.get().body().empty() ||
               server.request.get().base().count("Payment-Signature") != 0) {
        return {};
    }
    // Result owns all response data after the TLS adapter and fixture are destroyed.
    return result;
}

module;

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <variant>

module onchain.identity.verify;

import onchain.core;
import onchain.encoding.json;

namespace onchain::identity::verify {

namespace {

namespace json = encoding::json;

constexpr std::size_t maximumActionSize{128};

constexpr std::size_t maximumTokenSize{4096};

bool validAction(std::string_view action)
{
    return !action.empty() && action.size() <= maximumActionSize &&
           std::ranges::all_of(action, [](char value) {
               return (value >= 'a' && value <= 'z') || (value >= '0' && value <= '9') ||
                      value == '_';
           });
}

bool validToken(std::string_view token)
{
    return !token.empty() && token.size() <= maximumTokenSize &&
           std::ranges::all_of(token, [](char value) {
               return value >= '!' && value <= '~';
           });
}

auto stringField(const json::Node& object, std::string_view key) -> const json::Node*
{
    const auto* value = json::field(object, key);
    return value && value->kind == json::Kind::String ? value : nullptr;
}

}

auto decodeResponse(std::uint16_t status, std::string_view body, const Policy& policy)
    -> std::expected<Report, Failure>
{
    if (!validAction(policy.action) || policy.wallet == core::Address{core::Address::Bytes{}}) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    if (body.size() > maximumResponseSize) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    if (status != 200 && status != 400 && status != 401 && status != 404) {
        return std::unexpected{Failure{Error::UnsupportedStatus}};
    }
    const auto object = json::parse(body, 4, 32);
    if (!object) {
        return std::unexpected{Failure{object.error()}};
    }
    if (object->kind != json::Kind::Object) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (status == 200) {
        const auto* wallet = stringField(*object, "wallet");
        const auto* action = stringField(*object, "action");
        const auto* token = stringField(*object, "token");
        if (object->children.size() != 3 || !wallet || !action || !token ||
            !validAction(action->text) || !validToken(token->text)) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        const auto address = core::Address::fromHex(wallet->text);
        if (!address) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        if (*address != policy.wallet) {
            return std::unexpected{Failure{Error::WalletMismatch}};
        }
        if (action->text != policy.action) {
            return std::unexpected{Failure{Error::ActionMismatch}};
        }
        return Report{TokenReport{*address, action->text, token->text}};
    }
    if (status == 400) {
        const auto* code = json::field(*object, "code");
        const auto* message = stringField(*object, "message");
        const auto* details = json::field(*object, "details");
        if (object->children.size() == 3 && code && code->kind == json::Kind::Number &&
            code->text == "9" && message && message->text == "verification_traits_not_satisfied" &&
            details && details->kind == json::Kind::Array && details->children.empty()) {
            return Report{Rejection::TraitsNotSatisfied};
        }
    } else {
        const auto* error = stringField(*object, "error");
        if (object->children.size() == 1 && error) {
            if (status == 404 && error->text == "verification_not_found") {
                return Report{Rejection::VerificationNotFound};
            }
            if (status == 401 && error->text == "unauthorized") {
                return Report{Rejection::Unauthorized};
            }
        }
    }
    return std::unexpected{Failure{Error::InvalidSchema}};
}

}

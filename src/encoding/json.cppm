module;

#include <cstddef>
#include <expected>
#include <string>
#include <string_view>
#include <vector>

export module onchain.encoding.json;

export namespace onchain::encoding::json {

/** @brief Shared bounded JSON input profile. */
inline constexpr std::size_t maximumMessageSize{1024 * 1024};

/** @brief Maximum nested containers. */
inline constexpr std::size_t maximumDepth{32};

/** @brief Maximum value count including the root. */
inline constexpr std::size_t maximumNodes{4096};

/** @brief Maximum decoded object key length. */
inline constexpr std::size_t maximumKeySize{256};

/** @brief Structural JSON decoding failure. */
enum class Error {
    SizeLimit,
    DepthLimit,
    NodeLimit,
    DuplicateKey,
    InvalidJson
};

/** @brief Exact JSON value kind; numbers retain their original spelling. */
enum class Kind {
    Null,
    Bool,
    Number,
    String,
    Object,
    Array
};

/** @brief Owning passive JSON tree; only parse establishes structural validity. */
struct Node final {
    Kind kind{Kind::Null};
    std::string key{};
    std::string text{};
    std::vector<Node> children{};
};

/** @brief Decode complete JSON with duplicate rejection and bounded resources.
 * @note The caller may reduce depth and node budgets, not increase them.
 * Input is borrowed only during the call; allocation failure may propagate.
 */
[[nodiscard]] auto parse(std::string_view input, std::size_t depthLimit = maximumDepth,
                         std::size_t nodeLimit = maximumNodes) -> std::expected<Node, Error>;

/** @brief Borrow a named child from a live object, or return nullptr. */
[[nodiscard]] const Node* field(const Node& node, std::string_view key);

}

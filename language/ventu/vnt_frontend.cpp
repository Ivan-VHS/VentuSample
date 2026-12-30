#include "vnt_frontend.hpp"

#include <utility>

namespace ventu::vnt {

CompileResult compile(std::string_view source) {
    auto parsed = parse(source);
    if (!parsed.success()) return {std::nullopt, std::move(parsed.diagnostics), {}};
    auto checked = check(*parsed.module);
    return {std::move(parsed.module), std::move(checked.diagnostics), std::move(checked.topological_order)};
}

} // namespace ventu::vnt

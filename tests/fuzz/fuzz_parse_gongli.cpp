#include <cstddef>
#include <cstdint>
#include <string_view>

#include "qimen/engine/chart_data_factory.h"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    const std::string_view input(reinterpret_cast<const char*>(data), size);
    (void)qimen::parse_gongli(input);
    return 0;
}

export module pak:errors;

import std;

namespace pak::error {

    /*
        An error conveying that a read operation
        only managed to read a certain number of bytes.

        TODO: Mark as an EOF error.
    */
    export struct partial_read {
        /* The number of bytes which were able to be read. */
        std::size_t num_bytes_read;

        constexpr auto operator ==(const partial_read &) const -> bool = default;
    };

}

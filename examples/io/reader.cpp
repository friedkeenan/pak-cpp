/*
    In this example, we will implement
    a custom 'pak::reader' type, which
    one can then plug into the APIs for
    unpacking data types and packet objects.
*/

import std;
import pak;

/*
    We will create a 'hex_reader' type
    which will take in a 'std::string'
    of hex data and will output bytes.

    For a type 'T' to model 'pak::reader',
    it must inherit from 'pak::reader_interface<T>'.
*/
struct hex_reader : pak::reader_interface<hex_reader> {
    /* The string which will hold our provided hex data. */
    std::string _hex;

    hex_reader(std::string hex) : _hex(std::move(hex)) {}

    /*
        When we read a 'pak::byte'
        out of our hex string, there
        are two possible error cases.

        The first error case is if our
        string does not have enough
        characters to parse a byte from.

        In that case, we will only be
        able to perform a partial read,
        instead of reading all of what
        was requested from us. Pak-CPP
        provides its own error type for
        this case, 'pak::error::partial_read',
        which we can reuse for ourselves.

        The second error case occurs if
        our string has a character which
        is not a valid hexadecimal digit.

        We could also claim this as being
        the same error case as the above,
        and reuse the 'partial_read' error
        type, but if our string has invalid
        characters, who's to say whether any
        of our data was valid in the first place.

        And so, instead, we will define our
        own error type 'invalid_hex' which
        we can yield for this other error case.
    */
    struct invalid_hex {
        /*
            The digits which caused 'std::from_chars' to fail.
        */
        std::string invalid_digits;
    };

    /*
        A 'pak::reader' must implement the 'read_exactly_impl'
        method, which takes in a span of non-const 'pak::byte'
        as the output buffer to be filled by the reader.

        This method *must* write to every byte
        within the output buffer. If that cannot
        be achieved, then the method must yield
        an error via the 'pak::expected' return value.

        Our 'hex_reader' has the same error
        cases as was described earlier, which
        are enumerated in the return type.
    */
    auto read_exactly_impl(const std::span<pak::byte> output) -> pak::expected<void, pak::error::partial_read, invalid_hex> {
        for (auto i = 0uz; i < output.size(); ++i) {
            /*
                If our string does not
                have enough characters
                to pare a byte, then we
                yield a 'partial_read' error.
            */
            if (this->_hex.size() < 2) {
                return std::unexpected(
                    pak::error::partial_read{
                        .num_bytes_read = i
                    }
                );
            }

            /*
                'std::from_chars' needs an integer
                type to parse to, so we use the
                underlying type of 'pak::byte'.
            */
            std::underlying_type_t<pak::byte> byte_value;

            const auto [ptr, ec] = std::from_chars(
                this->_hex.data(), this->_hex.data() + 2,
                byte_value,
                16
            );

            /*
                If 'std::from_chars' returned an error,
                or if it did not parse both digits,
                then we yield an 'invalid_hex' error.
            */
            if (ec != std::errc{} or ptr != this->_hex.data() + 2) {
                return std::unexpected(
                    invalid_hex{
                        .invalid_digits = this->_hex.substr(0, 2)
                    }
                );
            }

            /*
                We erase the first two characters and
                move our reader forward by one byte.
            */
            this->_hex.erase(0, 2);

            /*
                We assign the parsed byte value
                to the corresponding output byte.
            */
            output[i] = pak::byte{byte_value};
        }

        return {};
    }

    /*
        A reader may optionally report how
        many bytes it has left before it is
        expended. To do so, it must implement
        the 'remaining_bytes_impl' method, which
        will then cause the reader to model
        the 'pak::sized_reader' concept.

        This method does not need to take
        into account any error cases that
        would cause reading to end prematurely.
    */
    auto remaining_bytes_impl() const -> std::size_t {
        /*
            We have two characters for each byte we hold.
        */
        return this->_hex.size() / 2;
    }

    /*
        A reader may also optionally report
        whether it is at the end of its data.

        If the reader already is a
        'pak::sized_reader', then it
        does not need to implement
        anything more in order to do this.

        Otherwise, a reader may implement
        the 'is_at_end_impl' method.

        This will then cause the reader to
        model the 'pak::bounded_reader' concept.

        If a reader does not model the
        'pak:;bounded_reader' concept,
        then the reader is considered
        to have no end to its data.

        Our 'hex_reader' gets this functionality
        already, since we implement the
        'remaining_bytes_impl' method,
        but hypothetically we could use
        a more performant implementation
        for checking whether there's any
        remaining bytes at all.
    */
    auto is_at_end_impl() const -> bool {
        /*
            We are at the end if there are
            not enough characters to parse
            a single byte.
        */
        return this->_hex.size() < 2;
    }
};

/* Our 'hex_reader' does indeed model 'pak::reader'. */
static_assert(pak::reader<hex_reader>);

/* And it models 'pak::sized_reader'. */
static_assert(pak::sized_reader<hex_reader>);

/* And it models 'pak::bounded_reader'. */
static_assert(pak::bounded_reader<hex_reader>);

/*
    We can enable basic formatting for
    a type 'T' by having its 'std::formatter'
    specialization inherit from 'pak::basic_formatter<T>'.

    The basic formatting will format each member
    of the object with designated initializers.

    We enable this with our 'invalid_hex' error type
    so that we can easily print it out for debugging.
*/
template<>
struct std::formatter<hex_reader::invalid_hex> : pak::basic_formatter<hex_reader::invalid_hex> {};

struct example_packet {
    pak::field number = pak::leb128(^^int);
    pak::field array  = pak::uint8[pak::uint8];
};

int main() {
    /*
        We declare our 'hex_reader'
        as non-consst since reading
        is a mutable operation.
    */
    auto reader = hex_reader("01020304007F05060708090A");

    /*
        We can use our reader directly
        by calling the 'read_exactly'
        method, which calls through to
        our 'read_exactly_impl' method.
    */
    std::array<pak::byte, 3> direct_bytes;
    const auto direct_result = reader.read_exactly(direct_bytes);

    /*
        Reading returns a 'pak::expected',
        which we check for any error.
    */
    if (direct_result.has_error()) {
        std::println("Calling 'read_exactly' directly failed: {}", direct_result.error_unchecked());

        return 1;
    }

    std::println("Direct bytes: {}", direct_bytes);

    /*
        We can also use our reader
        in order to unpack a data type.
    */
    const auto data_type_result = pak::uint16.unpack(reader);

    /*
        Unpacking a data type returns
        a 'pak::expected', which we
        check for any error.

        A data type will (most likely)
        include all the error cases of
        the corresponding reader when
        unpacking, but also could add
        its own additional error cases,
        if for instance the corresponding
        bytes are unable to be parsed
        into a corresponding value.
    */
    if (data_type_result.has_error()) {
        std::println("Reading via a data type failed: {}", data_type_result.error_unchecked());

        return 1;
    }

    std::println("Unpacked data type: {}", *data_type_result);

    /*
        We can also use our reader
        in order to unpack a packet.
    */
    const auto packet_result = pak::packet<example_packet>::unpack(reader);

    /*
        As with data types, unpacking a packet
        is also a possibly-fallible operation.
    */
    if (packet_result.has_error()) {
        std::println("Reading via a packet failed: {}", packet_result.error_unchecked());

        return 1;
    }

    std::println("Unpacked packet: {}", *packet_result);
}

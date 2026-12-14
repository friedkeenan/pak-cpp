/*
    In this example, we will implement
    a custom 'pak::writer' type, which
    one can then plug into the APIs for
    packing data types and packet objects.
*/

import std;
import pak;

/*
    We will create a 'hex_writer' type
    which will take in bytes and write
    them in hex form to a 'std::string'.

    For a type 'T' to model 'pak::writer',
    it must inherit from 'pak::writer_interface<T>'.
*/
struct hex_writer : pak::writer_interface<hex_writer> {
    /* The string which will hold our written hex data. */
    std::string _hex;

    hex_writer() = default;

    /*
        A 'pak::writer' must implement the 'write_exactly_impl'
        method, which takes in a span of 'const pak::byte' as
        the input data which is to be written to the writer.

        This method *must* write every single byte within
        the input data in the given order, with no extra
        data being written beyond what is provided.

        If the method cannot achieve that, then an error
        must be yielded in the 'pak::expected' return value.

        Our "hex-writing" method is always able to write
        all of the input data, and so we are able to yield
        an infallible 'pak::expected<void>' return value.
    */
    auto write_exactly_impl(const std::span<const pak::byte> input) -> pak::expected<void> {
        for (const auto byte : input) {
            /*
                We format to the back of our
                string the two-wide hex-formatted
                underlying value of the 'pak::byte'.
            */
            std::format_to(std::back_inserter(this->_hex), "{:02X}", std::to_underlying(byte));
        }

        return {};
    }

    /* An accessor for our internal hex data. */
    auto hex() const -> std::string {
        return this->_hex;
    }
};

/* Our 'hex_writer' does indeed model 'pak::writer'. */
static_assert(pak::writer<hex_writer>);

struct example_packet {
    pak::field number = pak::leb128(^^int);
    pak::field array  = pak::uint8[pak::uint8];
};

int main() {
    /*
        We declare our 'hex_writer'
        as non-const because writing
        is a mutating operation.
    */
    auto writer = hex_writer();

    /*
        We can use our writer directly
        by calling the 'write_exactly'
        method, which calls through to
        our 'write_exactly_impl' method.
    */
    const auto direct_result = writer.write_exactly(std::array{
        pak::byte{0x01},
        pak::byte{0x02},
        pak::byte{0x03}
    });

    /*
        Writing returns a 'pak::expected',
        which we check for any error.

        In this case, since writing to
        a 'hex_writer' is infallible,
        this condition will never be true.
    */
    if (direct_result.has_error()) {
        std::println("Calling 'write_exactly' directly failed: {}", direct_result.error_unchecked());

        return 1;
    }

    /*
        We can also use our writer
        in order to pack a data type.

        Here, we're packing a 'pak::uint16' with the value 4.
    */
    const auto data_type_result = pak::uint16.pack(writer, 4);

    /*
        Packing a data type returns
        a 'pak::expected', which we
        check for any error.

        Even though our 'hex_writer'
        is infallible, a data type
        could still fail to pack a
        value, and so could still
        add its own error cases to
        the 'pak::expected' result.
    */
    if (data_type_result.has_error()) {
        std::println("Writing via a data type failed: {}", data_type_result.error_unchecked());

        return 1;
    }

    const auto packet = pak::packet<example_packet>({
        .number = -1,
        .array  = {6, 7, 8, 9, 10}
    });

    /*
        We can also use our writer
        in order to pack a packet.
    */
    const auto packet_result = packet.pack(writer);

    /*
        As with packing data types,
        packing a packet is as well
        a possibly-fallible operation.
    */
    if (packet_result.has_error()) {
        std::println("Writing via a packet failed: {}", packet_result.error_unchecked());

        return 1;
    }

    /*
        Now after all that, we can
        see all the data that we
        wrote to our 'hex_writer'.
    */
    std::println("Hex string: {}", writer.hex());
}

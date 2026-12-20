# Pak-CPP

Pak-CPP is a C++26 library for serializing between raw byte data and usable, meaningful values.

In particular, it utilizes C++26 reflection in order to let you stay focused on the shape of your data, instead of on any boilerplate needed to implement that shape.

Here's an example of simple usage:

```cpp
import std;
import pak;

/* We declare a packet definition which describes the format of the raw data. */
struct my_packet {
    pak::field byte   = pak::int8;
    pak::field string = pak::prefixed_u8string(pak::uint8);
    pak::field array  = pak::uint16[2];
};

int main() {
    /* We acquire some raw data fitting the shape of our packet. */
    const auto raw_data = std::vector{
        /* A signed 8-bit value of '0'. */
        pak::byte{0x00},

        /* A UTF-8 string encoded in 4 bytes. */
        pak::byte{0x04},
        pak::byte{0x61}, /* a */
        pak::byte{0x62}, /* b */
        pak::byte{0x63}, /* c */
        pak::byte{0x64}, /* d */

        /* Two contiguous 16-bit, little-endian numbers, '1' and '2'. */
        pak::byte{0x01}, pak::byte{0x00},
        pak::byte{0x02}, pak::byte{0x00}
    };

    /* Then we construct a reader for the raw data. */
    auto reader = pak::range_reader(raw_data);

    /* Then we unpack a packet from the reader. */
    const auto packet = pak::packet<my_packet>::unpack(reader);

    /* The result of unpacking is a 'pak::expected'. */
    contract_assert(packet.has_value());

    /* Each field will have the appropriate value unpacked from the raw data. */
    contract_assert(*packet == pak::packet<my_packet>{{
        .byte   = 0,
        .string = u8"abcd",
        .array  = {1, 2}
    }});

    /* We can pack the packet into raw data. */
    const auto packed_data = packet->pack_to_vector();

    /* The result of packing is also a 'pak::expected'. */
    contract_assert(packed_data.has_value());

    /* The packed data will be the same as the initial raw data. */
    contract_assert(*packed_data == raw_data);
}
```

> [!NOTE]
>
> More examples can be found in the [`examples`](examples) directory.

## Features

- A declarative, simple API for defining packet structures.
- A correctness-first approach, with inputs validated when both unpacking and packing.
- The ability to define your own means of serializing between raw data and usable values.
- A composable API that allows you to easily leverage pre-existing code and reduce code duplication.
- A healthy set of provided features with general application, such as serializing numeric, string, and enum values.
- A C++26-native codebase, with APIs that integrate well with reflection.
- And more!

## Error Model

Pak-CPP will never throw an exception unless it is to rethrow an exception that occurred in user code. As such, Pak-CPP supports no-exceptions modes.

Instead, errors are propagated in return values via the `pak::expected` class. The `pak::expected` class is broadly similar to the `std::expected` class, except that the former allows an arbitrary number of error alternatives, instead of only one. For instance, if one had the following two error types:

```cpp
struct illegal_character_encountered {
    char c;
};

struct not_enough_characters {};
```

Then you could encapsulate both these error cases like so:

```cpp
template<typename Value>
using my_expected = pak::expected<Value,
    illegal_character_encountered,
    not_enough_characters
>;
```

It is even possible to encode an operations as being infallible by specifying no error types at all, like `pak::expected<int>`. Such a type will always hold a value, but will maintain the same interface as every other `pak::expected`, which is very helpful when writing generic code.

As well, a `pak::expected` is able to hold an lvalue reference as its value, like `pak::expected<int &>`. And, like with `std::expected`, a `void` type is also acceptable as a value type, like `pak::expected<void>`.

***

For any given interface in Pak-CPP, only the possible error cases of the given operation will make their way into a `pak::expected` return type. So for instance, unpacking a `pak::uint16` will merely forward on the error cases of the reader that's being unpacked from, whereas a `pak::prefixed_u8string` will forward on the error cases of the reader, but will as well add its own error case of whether UTF-8 validation failed.

This will result in a variety of distinct `pak::expected` types, which may be mixed together via "subsuming" one expected to another.

A given `pak::expected` may be subsumed to a different `pak::expected` type if all the error types of the former "source" expected are contained in the error types of the latter "destination" expected, and if the source expected's value type is convertible to the value type of the destination expected. For instance:

```cpp
pak::expected<int, error_1> source = ...;

pak::expected<int, error_1, error_2> destination = source;
```

Here, `source` has been subsumed to `destination`, which is allowed because `destination` is able to hold the `error_1` error type from `source`.

In the case that the source value type is not convertible to the destination value type, then a more explicit constructor needs to be used:

```cpp
pak::expected<int, error_1> source = std::unexpected(...);

pak::expected<void, error_1, error_2> destination = {pak::subsume_error, std::move(source)};
```

In order to call this constructor, you must pass the `pak::subsume_error` tag, and you **must** make sure that the source expected does in fact hold an error, otherwise you will introduce undefined behavior. The source must also be moved from, but that is enforced at compile time.

***

If you want to avoid bubbling up only the errors that are possible for your own operations, then you can take advantage of the fact that Pak-CPP defines all of its error types under the `pak::error` namespace, and build a `pak::expected` that contains all of them like so:

```cpp
template<typename Value>
using my_expected = [:
    pak::expected_rebinder(^^pak::expected<Value>)
        .with_added_errors_in({
            ^^pak::error
        })
        .build()
:];
```

You can even add your own additional errors in there too, and you could provide your own `my::error` namespace that you define all your errors in, similarly to Pak-CPP, and just as easily gather all your error types into a general `my_expected`.

## Packet Collections

Unfortunately, it's not possible to directly use a packet definition such as

```cpp
struct my_packet {
    pak::field byte   = pak::int8;
    pak::field string = pak::prefixed_u8string(pak::uint8);
    pak::field array  = pak::uint16[2];
};
```

In order to interact with the actual packet object. This `my_packet` class here remains untransformed, and is just a type containing a bunch of `pak::field` objects. So, to work with the actual packet object, it's required to pass this `my_packet` definition to the `pak::packet` template class, like as `pak::packet<my_packet>`.

That additional cruft can be a little annoying, and so Pak-CPP provides another feature to mitigate it: packet collections.

A packet collection acts as an analogue to a namespace, through which actual packet objects can be more easily interacted with. In order to best utilize a packet collection, one should put their packet definitions in their own dedicated namespace. So for instance:

```cpp
namespace definitions {
    struct my_packet {
        pak::field byte   = pak::int8;
        pak::field string = pak::prefixed_u8string(pak::uint8);
        pak::field array  = pak::uint16[2];
    };
}
```

And then, to create the packet collection, one can call `pak::collect_packets`:

```cpp
constexpr inline auto packets = [: pak::collect_packets(^^definitions) :];
```

Then, one can just interact directly with `packets.my_packet` similarly as if it were the direct packet class:

```cpp
const auto packet = packets.my_packet({
    .byte   = 0,
    .string = u8"abcd",
    .array  = {1, 2}
});
```

It's as well possible to call static methods on `packets.my_packet`, namely the `unpack` method, like so:

```cpp
const auto packet = packets.my_packet.unpack(...);
```

Which will have the same behavior as if one had called `pak::packet<definitions::my_packet>::unpack` instead.

The benefits are slimmer for a single packet, but as you define more and more packets, a packet collection may become more pleasant to work with.

## My Prior Work

This library is based on [my Python library Pak](https://github.com/friedkeenan/pak), the API of which I quite enjoy, and I began working on this library in order to see how well C++26 would enable me to match the interface of my Python library.

I wasn't initially sure of how serious of an approach I was trying to take in making this library, since it was mainly for my own learning and gratification, but as I began actually implementing the library, I realized that if I were to find myself serializing binary data in C++, then I would want to use this library's API for that. And so I dedicated myself to taking a serious, rigorous approach with this project.

Personally, I think it's turned out pretty good. I think there may even be some places where it's improved upon the design of my Python library.

## Missing Features

Much to my own dismay, Pak-CPP still has a few missing features. Included in those are:

- Documentation
    - I'm presently unaware of any automatic docs-generating tool that is able to handle C++26 reflection, let alone other cutting-edge features and syntax that Pak-CPP utilizes. If there is such a tool, please let me know about it so that I could generate reference docs at least.
    - Tutorial docs are also very important, but I am not a web developer and I would need to look a lot deeper into all the options for this.
    - In the meantime, examples can be found under the [`examples`](examples) directory.
- Fuzz Testing
    - This is likely more manageable to achieve than documentation, and likely more critical as well, but I've put it off because none of the options that I saw for fuzz testing with GCC looked immediately appealing to me. My hope is that when this project is able to support Clang as well, then this situation will be improved.
    - This project is still highly tested with unit tests, which are executed at both compile-time and runtime.
- Asynchronous I/O
    - Currently, unpacking and packing in Pak-CPP do not compose with asynchronous operations, i.e. those that need to be `co_await`ed.
    - My understanding is that the way to handle this as generically as I would like to would be to use the new-in-C++26 `std::execution` features. Unfortunately, GCC has not yet implemented `std::execution` (understandably so), and so this issue is blocked by that.
    - My Python library had the same issue, and in that project I was able to close this hole in a backwards-compatible way. Pak-CPP should be able to take a similar approach.
- Benchmarks
    - I just haven't gotten around to this yet, mainly.
    - I'm also not really sure what other solutions to benchmark against, but I really haven't looked too hard either.

export module pak:packet.subpacket;

import std;

import :const_error;
import :io.reader;
import :io.writer;
import :packet.core;
import :types.core;

namespace pak {

    namespace types {

        export template<pak::packet_definition Definition>
        struct subpacket : pak::data_type_interface<subpacket<Definition>> {
            using value_type = pak::packet<Definition>;

            static constexpr auto static_size_impl() -> std::size_t
                requires (value_type::has_static_size())
            {
                return value_type::static_size();
            }

            template<pak::reader R>
            static constexpr auto unpack_impl(R &reader) -> auto {
                return value_type::unpack(reader);
            }

            template<pak::writer W>
            static constexpr auto pack_impl(W &writer, const value_type &value) -> auto {
                return value.pack(writer);
            }
        };

    }

}

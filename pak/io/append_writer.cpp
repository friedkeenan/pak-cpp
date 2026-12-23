export module pak:io.append_writer;

import std;

import :byte;
import :io.writer;

namespace pak {

    namespace impl {

        template<typename Container>
        concept byte_appendable_container = (
            pak::byte_range<Container &>

            and requires(Container &c, const std::span<const pak::byte> input, const pak::byte byte) {
                requires (
                    requires { c.append_range(input); }
                    or requires { c.insert_range(c.end(), input); }
                    or requires { c.insert(c.end(), input.begin(), input.end()); }
                    or requires { c.emplace_back(byte); }
                    or requires { c.push_back(byte); }
                    or requires { c.insert(c.end(), byte); }
                );
            }
        );

    }

    export template<impl::byte_appendable_container Container>
    struct append_writer : pak::writer_interface<append_writer<Container>> {
        Container *_container;

        constexpr explicit append_writer(Container &container)
        :
            _container(std::addressof(container))
        {}

        /*
            NOTE: Writing to an 'append_writer' is an infallible operation.

            This is because the APIs for appending
            or inserting elements to containers
            generally aren't fallible themselves,
            at least when ignoring exceptions.

            There are some APIs like the 'try_push_back'
            et al. on 'std::inplace_vector' that are
            fallible in a way that we need, but it's
            not clear to me how one should prioritize
            fallible APIs over infallible ones.

            For instance, 'std::inplace_vector' provides
            a fallible 'try_push_back' method, but only
            provides an infallible version of the
            'append_range' method, the latter of which
            would certainly signal our intent more,
            and would hypothetically be more optimal.

            So should one prioritize plain 'append_range'
            over the fallible 'try_push_back'? I don't know.

            And because I don't know how to resolve that,
            we just ignore all the possible fallible APIs
            and only use the "infallible" ones.
        */
        constexpr auto write_exactly_impl(this append_writer &self, const std::span<const pak::byte> input) -> pak::expected<void> {
            if constexpr (requires { self._container->append_range(input); }) {
                self._container->append_range(input);
            } else if constexpr (requires { self._container->insert_range(self._container->end(), input); }) {
                self._container->insert_range(self._container->end(), input);
            } else if constexpr (requires { self._container->insert(self._container->end(), input.begin(), input.end()); }) {
                self._container->insert(self._container->end(), input.begin(), input.end());
            } else {
                for (const auto byte : input) {
                    if constexpr (requires { self._container->emplace_back(byte); }) {
                        self._container->emplace_back(byte);
                    } else if constexpr (requires { self._container->push_back(byte); }) {
                        self._container->push_back(byte);
                    } else {
                        self._container->insert(self._container->end(), byte);
                    }
                }
            }

            return {};
        }
    };

}

module pak:impl.dummy_range;

import std;

namespace pak::impl {

    /* A dummy type which has the bare minimum of the input range interface. */
    template<typename T>
    struct dummy_range {
        struct sentinel {};

        struct iterator {
            using iterator_concept  = std::input_iterator_tag;
            using iterator_category = std::input_iterator_tag;

            using difference_type = signed char;

            using reference_type = T;
            using value_type     = T;

            auto operator  *(this const iterator &) -> T;
            auto operator ++(this iterator &)       -> iterator &;
            auto operator ++(this iterator &, int)  -> void;

            auto operator ==(this const iterator &, sentinel) -> bool;

            iterator(const iterator &) = delete;
            auto operator =(this iterator &, const iterator &) -> iterator & = delete;

            iterator(iterator &&);
            auto operator =(this iterator &, iterator &&) -> iterator &;
        };

        dummy_range() = delete;

        template<typename U>
        friend auto begin(const dummy_range<U> &) -> iterator;

        template<typename U>
        friend auto end(const dummy_range<U> &) -> sentinel;
    };

}

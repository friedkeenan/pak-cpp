/*
    In this example, we'll look at the
    'pak::const_error' function, which
    allows one to abort constant evaluation
    while emitting a useful error message.

    It serves approximately the same
    role as throwing an exception during
    constant evaluation, but it is still
    able to be used in a no-exceptions mode.
*/

import std;
import pak;

/*
    Here, we define a function which returns
    a custom ID for a given type, which one
    could imagine being used for some custom
    runtime type information or the like.

    Howwever, this implementation only supports
    getting an ID of either the 'int' or 'float'
    types, and not for any other types.

    And so for those other types, we fall
    into a call to 'pak::const_error', which
    will emit a useful error message and
    show the type which caused the error.
*/
consteval auto custom_type_id(std::meta::info type) -> std::size_t {
    type = dealias(type);

    if (type == ^^int) {
        return 0;
    }

    if (type == ^^float) {
        return 1;
    }

    /*
        'pak::const_error' is marked as
        '[[noreturn]]', which lets us
        avoid returning some dummy value.
    */
    pak::const_error(
        "Cannot determine a type ID for the provided type",

        {type}
    );
}

/* 'int' gets an ID of '0'. */
static_assert(custom_type_id(^^int) == 0);

/* 'float' gets an ID of '1'. */
static_assert(custom_type_id(^^float) == 1);

consteval {
    /*
        Uncommenting the following line will
        result in a compiler error, since
        we cannot provide an ID for 'char'.

        The resulting compiler error will
        include a traceback, and the error
        message from the 'pak::const_error'
        call, along with the error-causing type.
    */
    // (void) custom_type_id(^^char);
}

/*
    An attempted constant evaluation which gets
    aborted by a call to 'pak::const_error' also
    produces an error which can interact with
    SFINAE, and thus can affect overload resolution.

    Here in the primary overload, we try
    to initialize a template parameter with
    a call to our 'custom_type_id' function.

    With supported types, this overload will
    get chosen and things will go on as normal.

    However, with unsupported types, a substitution
    failure will occur, and this primary overload
    will be culled from the available overloads.
*/
template<typename T, auto TypeID = custom_type_id(^^T)>
constexpr auto print_type_id_impl(int) -> void {
    std::println("Type ID: {}", TypeID);
}

/*
    This secondary overload will only
    be used for types which are not
    supported by our 'custom_type_id'
    function, after failing to substitute
    into the above primary overload.
*/
template<typename>
constexpr auto print_type_id_impl(...) -> void {
    std::println("Type ID: N/A");
}

/*
    This is the interface the user will
    call, so that we're able to hide our
    SFINAE-based implementation.
*/
template<typename T>
constexpr auto print_type_id() -> void {
    /*
        We call our SFINAE-based implementation
        function to choose the correct overload.
    */
    print_type_id_impl<T>(0);
}

int main() {
    /*
        These calls will correctly print their IDs.
    */
    print_type_id<int>();
    print_type_id<float>();

    /*
        Since 'char' is unsupported by the
        'custom_type_id' function, this call
        will print 'N/A' in place of an ID.
    */
    print_type_id<char>();
}

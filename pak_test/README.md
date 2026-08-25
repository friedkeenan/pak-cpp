This is just a small library, put under the `pak` namespace, which takes advantage of C++26 reflection in order to make testing a bit nicer.

## Defining A Test

In order to define a test, one simply adds the `[[=pak::test]]` annotation to a function within the global namespace, like so:

```cpp
[[=pak::test]]
constexpr auto test_some_feature() -> void {
    /* ... */
}
```

A test function must take no arguments, must return `void`, and must also be `constexpr`.

In order to check a certain condition, one can use the `pak::expect` function, like so:

```cpp
[[=pak::test]]
constexpr auto test_some_feature() -> void {
    const int sum = 2 + 2;

    pak::expect(sum == 4);
}
```

In the event of a failed expectation, an error will be printed and the test program will exit with a failure code.

## Executing Tests

In order to execute the tests in a given file, simply define `main` like so:

```cpp
int main() {
    pak::test_all();
}
```

By default, all tests will be executed both at compile time, using constant evaluation, and at runtime. If one defines `PAK_TEST_CONSTEVAL` to be `0`, then tests will only be executed at runtime.

## CMake Integration

In order to register a test file with CMake, one can go into the [CMakeLists.txt file under the 'tests' directory](../tests/CMakeLists.txt) and add a test with the `pak_test` function. For example, for a test file located at `tests/path/to/test.cpp`, one would add that file like so:

```cmake
pak_test(path/to/test)
```

Note that there is no `.cpp` extension added.

Doing this will add the two targets of `test_path_to_test` and `test_path_to_test_r`. The former will execute tests at both compile-time and runtime, while the latter, suffixed with `_r`, will only execute tests at runtime.

Only executing a test at runtime is useful for when a test is running into an error, and you want something that's more manageable to debug, which constant evaluation can struggles with.

At the beginning of the test file, one needs to only add `import pak.test;` to the beginning, and this will pull in the test facilities along with the `pak` and `std` modules.

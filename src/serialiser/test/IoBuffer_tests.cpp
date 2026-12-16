#pragma clang diagnostic push
#pragma ide diagnostic ignored "LoopDoesntUseConditionVariableInspection"
#pragma ide diagnostic ignored "cppcoreguidelines-avoid-magic-numbers"
#include <catch2/catch.hpp>

#include <algorithm>
#include <array>
#include <concepts>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory_resource>
#include <span>
#include <string_view>
#include <vector>

#include <Debug.hpp>
#include <Formatter.hpp>
#include <IoBuffer.hpp>

#define N_SAMPLES 500

namespace {
template<typename... Args>
constexpr bool erasedResourcesRequirePolicy = !std::constructible_from<opencmw::IoBuffer, Args..., std::pmr::memory_resource *>
                                           && !std::constructible_from<opencmw::IoBuffer, Args..., std::pmr::polymorphic_allocator<uint8_t>>
                                           && std::constructible_from<opencmw::IoBuffer, Args..., std::pmr::memory_resource *, opencmw::IoBuffer::ResourcePolicy>
                                           && std::constructible_from<opencmw::IoBuffer, Args..., std::pmr::polymorphic_allocator<uint8_t>, opencmw::IoBuffer::ResourcePolicy>;

static_assert(erasedResourcesRequirePolicy<std::size_t>);
static_assert(erasedResourcesRequirePolicy<const char *, std::size_t>);
static_assert(erasedResourcesRequirePolicy<std::span<uint8_t>>);
static_assert(erasedResourcesRequirePolicy<uint8_t *, std::size_t>);
static_assert(std::constructible_from<opencmw::IoBuffer, std::span<uint8_t>, bool>);
static_assert(std::constructible_from<opencmw::IoBuffer, uint8_t *, std::size_t, bool>);
} // namespace

template<typename T>
constexpr T arraySum(const T &n) {
    return n * (n + 1) / 2;
}

TEST_CASE("IoBuffer() - constructor", "[IoBuffer]") {
    opencmw::debug::resetStats();
    {
        opencmw::debug::Timer timer("IoBuffer() - constructor", 30);
        // basic tests
        opencmw::IoBuffer  a;
        const std::size_t &cap = a.capacity();
        REQUIRE(a.capacity() == 0);
        REQUIRE(cap == a.capacity());
        REQUIRE_NOTHROW(a.reserve(100));
        REQUIRE(a.capacity() == 100);
        REQUIRE_NOTHROW(a.shrink_to_fit());
        REQUIRE(a.capacity() == 0);
    }
    REQUIRE(opencmw::debug::alloc == opencmw::debug::dealloc); // a memory leak occurred
}

TEST_CASE("IoBuffer(const char*) - constructor", "[IoBuffer]") {
    opencmw::debug::resetStats();
    {
        opencmw::debug::Timer timer("IoBuffer(const char*) - constructor", 30);
        opencmw::IoBuffer     a("Hello World!");
        REQUIRE(a.asString() == "Hello World!");
        REQUIRE(a.size() == 12);
        REQUIRE(!a.empty());
        opencmw::IoBuffer null(nullptr);
        REQUIRE(null.asString() == "");
        REQUIRE(null.size() == 0);
        REQUIRE(null.empty());
    }

    REQUIRE(opencmw::debug::alloc == opencmw::debug::dealloc); // a memory leak occurred
}

TEST_CASE("IoBuffer(&other) constructor", "[IoBuffer]") {
    opencmw::debug::resetStats();
    { // test copy constructor
        opencmw::debug::Timer timer("IoBuffer(&other) constructor", 30);

        opencmw::IoBuffer     b(100);
        REQUIRE(b.size() == 0);
        REQUIRE_NOTHROW(b.put(42));
        REQUIRE(42 == b.get<int>()); // advances read position
        REQUIRE(b.position() == sizeof(int));
        REQUIRE(b.size() == sizeof(int));
        REQUIRE(b.capacity() == 100);
        opencmw::IoBuffer c(b);
        REQUIRE(c.position() == b.position());
        REQUIRE(c.capacity() == b.capacity());
        REQUIRE(c.size() == b.size());
        c.reset();
        REQUIRE(42 == c.get<int>());
        REQUIRE_NOTHROW(c.clear());
        REQUIRE(c.position() == 0);
        REQUIRE(c.size() == 0);
    }
    REQUIRE(opencmw::debug::alloc == opencmw::debug::dealloc); // a memory leak occurred
}

TEST_CASE("IoBuffer(&&other) constructor", "[IoBuffer]") {
    opencmw::debug::resetStats();
    { // test copy constructor
        opencmw::debug::Timer timer("IoBuffer(&other) constructor", 30);

        opencmw::IoBuffer     a(opencmw::IoBuffer(100));
        REQUIRE(a.size() == 0);
        REQUIRE_NOTHROW(a.put(42));
        REQUIRE(42 == a.get<int>()); // advances read position
        REQUIRE(a.position() == sizeof(int));
        REQUIRE(a.size() == sizeof(int));
        REQUIRE(a.capacity() == 100);
    }
    REQUIRE(opencmw::debug::alloc == opencmw::debug::dealloc); // a memory leak occurred
}

TEST_CASE("IoBuffer copy construction (IoBuffer c = b)", "[IoBuffer]") {
    opencmw::debug::resetStats();
    {
        opencmw::debug::Timer timer("IoBuffer copy construction (IoBuffer c = b)", 30);

        opencmw::IoBuffer     b(100);
        REQUIRE(b.size() == 0);
        REQUIRE_NOTHROW(b.put(42));
        REQUIRE(42 == b.get<int>()); // advances read position
        REQUIRE(b.position() == sizeof(int));
        REQUIRE(b.size() == sizeof(int));
        REQUIRE(b.capacity() == 100);
        opencmw::IoBuffer c = b;
        REQUIRE(c.position() == b.position());
        REQUIRE(c.capacity() == b.capacity());
        REQUIRE(c.size() == b.size());
        c.reset();
        REQUIRE(42 == c.get<int>());
    }
    REQUIRE(opencmw::debug::alloc == opencmw::debug::dealloc); // a memory leak occurred
}

TEST_CASE("IoBuffer syntax - primitives", "[IoBuffer]") {
    opencmw::debug::resetStats();
    {
        opencmw::debug::Timer timer("IoBuffer syntax -prim", 30);
        opencmw::IoBuffer     a;
        a.put(static_cast<int8_t>(43));
        a.put(static_cast<int16_t>(41));
        a.put(42);
        a.put(static_cast<int64_t>(44));
        a.put(45.F);
        a.put(46.);

        // reset read position and read values
        a.reset();
        REQUIRE(43 == a.get<int8_t>());
        REQUIRE(41 == a.get<int16_t>());
        REQUIRE(42 == a.get<int>());
        REQUIRE(44 == a.get<int64_t>());
        REQUIRE(45.F == a.get<float>());
        REQUIRE(46. == a.get<double>());

        a.reset();
        short test1a = a.get<int8_t>(); // copy of IoBuffer content
        REQUIRE(43 == test1a);
        test1a = 5;
        REQUIRE(5 == test1a);
        auto &test1b = a.at<int8_t>(0); // test1b refers to actual IoBuffer memory block
        REQUIRE(43 == test1b);
        a.at<short>(0) = 5;           // '0' == index within IoBuffer
        REQUIRE(5 == a.at<short>(0)); // in-place change
        REQUIRE_THROWS_AS(a.at<short>(1000), std::out_of_range);
    }
    REQUIRE(opencmw::debug::alloc == opencmw::debug::dealloc); // a memory leak occurred
    opencmw::debug::resetStats();
}

TEST_CASE("IoBuffer by-element access", "[IoBuffer]") {
    opencmw::debug::Timer timer("IoBuffer access -element", 30);
    opencmw::IoBuffer     a;
    a.reserve(N_SAMPLES * sizeof(int));
    std::vector<int32_t> b(N_SAMPLES);

    for (int i = 0; i < 100; ++i) {
        if (a.size() % 5 == 0) {
            a.resize(0);
        }
        std::iota(std::begin(b), std::end(b), a.size() / sizeof(int) + 1);

        for (int element : b) {
            a.put(element);
        }

        REQUIRE(std::accumulate(reinterpret_cast<int *>(a.data()), reinterpret_cast<int *>(a.data() + a.size()), 0) == arraySum(static_cast<long>(a.size() / 4))); // NOLINT - valid use of reinterpret_cast
    }
}

TEST_CASE("IoBuffer syntax - string", "[IoBuffer]") {
    opencmw::debug::resetStats();
    {
        using namespace std::literals;
        opencmw::debug::Timer timer("IoBuffer syntax -string", 30);
        opencmw::IoBuffer     a;
        const std::string     helloWorld("Hello World!");
        const std::string     helloWorldUtf8("Γειά σου Κόσμε!");
        a.put("Hello World!"sv);
        a.put("Γειά σου Κόσμε!"sv);
        a.put(helloWorld);
        a.put(helloWorldUtf8);
        a.put(std::string_view("Hello World!"));
        a.put(std::string_view("Γειά σου Κόσμε!"));

        // reset read position and read values
        a.reset();
        REQUIRE("Hello World!" == a.get<std::string>());
        REQUIRE("Γειά σου Κόσμε!" == a.get<std::string>());
        REQUIRE(helloWorld == a.get<std::string>());
        REQUIRE(helloWorldUtf8 == a.get<std::string>());
        REQUIRE("Hello World!" == a.get<std::string>());
        REQUIRE("Γειά σου Κόσμε!" == a.get<std::string>());

        // reset read position and read values
        a.reset();
        REQUIRE("Hello World!" == a.get<std::string_view>());
        REQUIRE("Γειά σου Κόσμε!" == a.get<std::string_view>());
        REQUIRE(helloWorld == a.get<std::string_view>());
        REQUIRE(helloWorldUtf8 == a.get<std::string_view>());
        REQUIRE("Hello World!" == a.get<std::string_view>());
        REQUIRE("Γειά σου Κόσμε!" == a.get<std::string_view>());
    }
    REQUIRE(opencmw::debug::alloc == opencmw::debug::dealloc); // a memory leak occurred
    opencmw::debug::resetStats();
}

TEST_CASE("IoBuffer syntax - string arrays", "[IoBuffer]") {
    opencmw::debug::resetStats();
    {
        using namespace std::literals;
        opencmw::debug::Timer           timer("IoBuffer syntax -string arrays", 30);
        opencmw::IoBuffer               buffer;
        std::vector<std::string>        stringVectorRef     = { "Hello World!", "Hello World!", "Hello World!" };
        std::vector<std::string_view>   stringViewVectorRef = { "Hello World!"sv, "Hello World!"sv, "Hello World!"sv };
        std::array<std::string, 3>      stringArrayRef      = { "Hello World!", "Hello World!", "Hello World!" };
        std::array<std::string_view, 3> stringViewArrayRef  = { "Hello World!"sv, "Hello World!"sv, "Hello World!"sv };

        buffer.put(stringVectorRef);
        buffer.put(stringViewVectorRef);
        buffer.put(stringArrayRef);
        buffer.put(stringViewArrayRef);

        // reset read position and read values -- read in-place
        {
            buffer.reset();
            std::vector<std::string>        stringVector;
            std::vector<std::string_view>   stringViewVector;
            std::array<std::string, 3>      stringArray;
            std::array<std::string_view, 3> stringViewArray;
            REQUIRE(stringVectorRef == buffer.getArray(stringVector));
            REQUIRE(stringViewVectorRef == buffer.getArray(stringViewVector));
            REQUIRE(stringArrayRef == buffer.getArray(stringArray));
            REQUIRE(stringViewArrayRef == buffer.getArray(stringViewArray));
        }

        // reset read position and read values -- read in-place
        {
            buffer.reset();
            std::vector<std::string>        stringVector;
            std::vector<std::string_view>   stringViewVector;
            std::array<std::string, 3>      stringArray;
            std::array<std::string_view, 3> stringViewArray;
            REQUIRE(stringVectorRef == buffer.get(stringVector));
            REQUIRE(stringViewVectorRef == buffer.get(stringViewVector));
            REQUIRE(stringArrayRef == buffer.get(stringArray));
            REQUIRE(stringViewArrayRef == buffer.get(stringViewArray));
        }

        // reset read position and read values -- generate new class (via default rvalue parameter)
        {
            buffer.reset();
            std::vector<std::string>      stringVector;
            std::vector<std::string_view> stringViewVector;
            std::array<std::string, 3>    stringArray;
            REQUIRE(stringVectorRef == buffer.get<std::vector<std::string>>());
            REQUIRE(stringViewVectorRef == buffer.get<std::vector<std::string_view>>());
            REQUIRE(stringArrayRef == buffer.get<std::array<std::string, 3>>());
            REQUIRE(stringViewArrayRef == buffer.get<std::array<std::string_view, 3>>());
        }
    }
    REQUIRE(opencmw::debug::alloc == opencmw::debug::dealloc); // a memory leak occurred
    opencmw::debug::resetStats();
}

TEST_CASE("IoBuffer syntax - arrays", "[IoBuffer]") {
    opencmw::debug::resetStats();
    {
        using opencmw::ArrayOrVector;
        opencmw::debug::Timer timer("IoBuffer syntax -array", 30);
        opencmw::IoBuffer     buffer;
        auto                  oldBufferSize = buffer.size();

        constexpr auto        expectedSize  = []<typename T>(const T &value) {
            if constexpr (requires { value.size(); }) {
                return value.size() * sizeof(typename T::value_type) + sizeof(int32_t); // N.B. '+sizeof(int32_t)' for storing the array size
            }
            return sizeof(value) + sizeof(int32_t); // native array definition
        };
        const auto writeTest = [&buffer, &oldBufferSize, &expectedSize]<typename T, size_t size = 0>(const std::string field, T &&value) {
            const auto &msg = std::format("writeTest(IoBuffer&, '{}', ({})[{}])", field, opencmw::typeName<T>, opencmw::join(value, ", "));
            REQUIRE_MESSAGE(buffer.size() == oldBufferSize, msg);
            buffer.put(value);
            REQUIRE_MESSAGE((buffer.size() - oldBufferSize) == expectedSize(value), msg);
            oldBufferSize += expectedSize(value);
        };

        // add arrays
        constexpr const int arraySize           = 5;
        constexpr const int intArray[arraySize] = { 1, 2, 3, 4, 5 }; // NOLINT c-style arrays
        writeTest("intArray", intArray);

        const std::vector<int> inputIntVector(intArray, intArray + arraySize); // NOLINT not nice init via c-style array
        writeTest("inputIntVector", inputIntVector);

        constexpr const double doubleArray[5] = { 1.1, 2.2, 3.3, 4.4, 5.5 }; // NOLINT c-style arrays
        writeTest("doubleArray", doubleArray);

        const std::vector<double> inputDoubleVector(doubleArray, doubleArray + arraySize); // NOLINT not nice init via c-style array
        writeTest("inputDoubleVector", inputDoubleVector);

        std::array<int, 5> array = { 1, 2, 3, 4, 5 };
        writeTest("array", array);

        // bool vector & bool array
        std::vector<bool> boolVector = { false, true, false, true, false };
        writeTest("boolVector", boolVector);
        std::array<bool, 5> boolArray = { true, false, true, false, true };
        writeTest("boolArray", boolArray);

        // unnamed array
        buffer.put({ 1, 2, 3, 4, 5 });

        // retrieve arrays

        // variant A: allocating a new vector
        std::vector<int> recoveredIntVector = buffer.getArray<int>();
        REQUIRE(inputIntVector == recoveredIntVector);
        REQUIRE(inputIntVector == buffer.getArray(recoveredIntVector, static_cast<size_t>(5)));
        // PRINT_VECTOR(recoveredIntVector1);

        // variant B: re-using existing vector
        std::vector<double> recoveredDoubleVector;
        recoveredDoubleVector = buffer.getArray(recoveredDoubleVector, 5);
        REQUIRE(inputDoubleVector == recoveredDoubleVector); // && "error while getting double vector"
        // PRINT_VECTOR(recoveredDoubleVector);
        REQUIRE(inputDoubleVector == buffer.getArray<double>(std::vector<double>(5), 5));

        std::array<int, 5> array2 = buffer.getArray<int, 5>();
        // PRINT_VECTOR(array2);
        REQUIRE(array == array2);

        // bool vector & bool array
        REQUIRE(std::vector<bool>{ false, true, false, true, false } == buffer.getArray(std::vector<bool>(), 5));
        REQUIRE(std::array<bool, 5>{ true, false, true, false, true } == buffer.getArray(std::array<bool, 5>(), 5));

        const auto         origPosition = buffer.position();
        std::array<int, 5> array3{ 0, 0, 0, 0, 0 };
        REQUIRE(array == buffer.getArray(array3, 5));
        // PRINT_VECTOR(array3);
        //  read unnamed array
        buffer.set_position(origPosition); // skip back
        REQUIRE(std::array<int, 5>{ 1, 2, 3, 0, 0 } == buffer.getArray<int, 5>(std::array<int, 5>{ 0, 0, 0, 0, 0 }, 3));
    }
    REQUIRE(opencmw::debug::alloc == opencmw::debug::dealloc); // a memory leak occurred
    opencmw::debug::resetStats();
}

TEST_CASE("IoBuffer syntax - navigation", "[IoBuffer]") {
    opencmw::debug::resetStats();
    {
        opencmw::debug::Timer timer("IoBuffer syntax -array", 30);
        opencmw::IoBuffer     buffer;

        buffer.put(std::vector<int>{ 1, 2, 3, 4, 5 }); // put some data into the buffer
        REQUIRE(buffer.position() == 0);
        buffer.skip(24);
        REQUIRE(buffer.position() == 24);
        REQUIRE_THROWS_AS(buffer.skip(5), std::out_of_range);
        REQUIRE_THROWS_AS(buffer.skip(-25), std::out_of_range);
        buffer.skip(-24);
        REQUIRE(buffer.position() == 0);
        buffer.skip(10);
        REQUIRE(buffer.position() == 10);

        buffer.shrink_to_fit();
        REQUIRE(buffer.capacity() == 24);
        buffer.reserve(20);
        REQUIRE(buffer.capacity() == 24);
        buffer.reserve_spare(10);
        REQUIRE(buffer.capacity() == 136);
    }
    REQUIRE(opencmw::debug::alloc == opencmw::debug::dealloc); // a memory leak occurred
    opencmw::debug::resetStats();
}

TEST_CASE("IoBuffer custom buffer", "[IoBuffer, PMR]") {
    using namespace std::literals;
    {
        opencmw::debug::Timer               timer("IoBuffer PMR", 30);
        std::array<uint8_t, 1000>           bytebuffer{};
        std::pmr::monotonic_buffer_resource memResource{ bytebuffer.data(), bytebuffer.size() };
        opencmw::IoBuffer                   buffer{ 0, &memResource };
        REQUIRE(buffer.capacity() == 0);
        buffer.put(1.337);
        buffer.put("Hello World!"sv);
        buffer.shrink_to_fit();
        REQUIRE(buffer.capacity() == 25);
        buffer.put({ 1, 2, 3, 4, 5, 6, 7 });
        buffer.shrink_to_fit();
        REQUIRE(buffer.capacity() == 57);
        buffer.reset();
        REQUIRE(buffer.get<double>() == 1.337);
        REQUIRE(buffer.get<std::string>() == "Hello World!");
    }
}

namespace {
struct RestoreDefaultResource {
    std::pmr::memory_resource *previous;
    ~RestoreDefaultResource() { std::pmr::set_default_resource(previous); }
};

struct TrackingResource : std::pmr::memory_resource {
    struct Allocation {
        void       *pointer;
        std::size_t bytes;
        std::size_t alignment;
    };

    std::vector<Allocation> live;
    std::size_t             allocations         = 0;
    std::size_t             deallocations       = 0;
    bool                    invalidDeallocation = false;

    ~TrackingResource() override {
        for (const auto &allocation : live) {
            std::pmr::new_delete_resource()->deallocate(allocation.pointer, allocation.bytes, allocation.alignment);
        }
    }

    void *do_allocate(std::size_t bytes, std::size_t alignment) override {
        auto *pointer = std::pmr::new_delete_resource()->allocate(bytes, alignment);
        live.push_back({ pointer, bytes, alignment });
        ++allocations;
        return pointer;
    }

    void do_deallocate(void *pointer, std::size_t bytes, std::size_t alignment) override {
        const auto allocation = std::ranges::find(live, pointer, &Allocation::pointer);
        if (allocation == live.end() || allocation->bytes != bytes || allocation->alignment != alignment) {
            invalidDeallocation = true;
            return;
        }
        std::pmr::new_delete_resource()->deallocate(pointer, bytes, alignment);
        live.erase(allocation);
        ++deallocations;
    }

    bool do_is_equal(const std::pmr::memory_resource &other) const noexcept override { return this == &other; }
};

struct CountingReallocator : opencmw::Reallocator {
    std::size_t allocations   = 0;
    std::size_t deallocations = 0;

    void       *do_allocate(std::size_t bytes, std::size_t) override {
        ++allocations;
        return malloc(bytes);
    }

    void do_deallocate(void *pointer, std::size_t, std::size_t) override {
        ++deallocations;
        free(pointer);
    }
};
} // namespace

TEST_CASE("IoBuffer retains custom resources through copies and ownership transfers", "[IoBuffer, PMR]") {
    using opencmw::IoBuffer;
    TrackingResource first;
    TrackingResource second;
    {
        IoBuffer source{ "abcd", 4, &first };
        IoBuffer target{ "xy", 2, &second };
        source.set_position(2);

        SECTION("copy construction and growth") {
            IoBuffer copy{ source };
            REQUIRE(first.allocations == 2);
            REQUIRE(copy.position() == 2);
            REQUIRE(copy.data() != source.data());
            copy.reserve(32);
            REQUIRE(first.allocations == 3);
            copy.shrink_to_fit();
            REQUIRE(first.allocations == 4);
            REQUIRE(copy.capacity() == 4);
            REQUIRE(copy.asString() == "abcd");
        }
        SECTION("copy assignment") {
            target = source;
            REQUIRE(first.allocations == 2);
            REQUIRE(second.deallocations == 1);
            REQUIRE(target.position() == 2);
            REQUIRE(target.asString() == "abcd");
        }
        SECTION("self copy assignment") {
            auto &same = source;
            source     = same;
            REQUIRE(first.allocations == 2);
            REQUIRE(source.position() == 2);
            REQUIRE(source.asString() == "abcd");
        }
        SECTION("move construction and reuse") {
            IoBuffer moved{ std::move(source) };
            REQUIRE(moved.position() == 2);
            REQUIRE(moved.asString() == "abcd");
            REQUIRE(source.empty());
            REQUIRE(source.position() == 0);
            REQUIRE(source.capacity() == 0);
            IoBuffer emptyCopy{ source };
            REQUIRE(emptyCopy.empty());
            source.put(42);
            REQUIRE(first.allocations == 2);
            REQUIRE(source.get<int>() == 42);
        }
        SECTION("move assignment") {
            target = std::move(source);
            REQUIRE(second.deallocations == 1);
            REQUIRE(target.asString() == "abcd");
            REQUIRE(target.position() == 2);
            REQUIRE(source.empty());
            REQUIRE(source.capacity() == 0);
            source.put(42);
            REQUIRE(first.allocations == 2);
            REQUIRE(source.get<int>() == 42);
        }
        SECTION("swap") {
            source.swap(target);
            source.reserve(32);
            target.reserve(32);
            REQUIRE(first.allocations == 2);
            REQUIRE(second.allocations == 2);
            REQUIRE(source.asString() == "xy");
            REQUIRE(target.asString() == "abcd");
            REQUIRE(target.position() == 2);
        }
    }
    REQUIRE_FALSE(first.invalidDeallocation);
    REQUIRE_FALSE(second.invalidDeallocation);
    REQUIRE(first.live.empty());
    REQUIRE(second.live.empty());
}

TEST_CASE("IoBuffer preserves realloc for derived and explicitly described resources", "[IoBuffer, PMR]") {
    using opencmw::IoBuffer;
    const int construction = GENERATE(0, 1, 2, 3, 4, 5);
    CAPTURE(construction);
    CountingReallocator resource;
    TrackingResource    ordinary;
    const auto          makeBuffer = [&]() -> IoBuffer {
        if (construction == 0) return IoBuffer{ 4, &resource };
        if (construction == 1) return IoBuffer{ "abcd", 4, &resource };
        if (construction == 2) return IoBuffer{ 4, static_cast<std::pmr::memory_resource *>(&resource), IoBuffer::ResourcePolicy::sameResourceWithRealloc };
        if (construction == 3) return IoBuffer{ 4, std::pmr::polymorphic_allocator<uint8_t>{ &resource }, IoBuffer::ResourcePolicy::sameResourceWithRealloc };
        auto *bytes = static_cast<uint8_t *>(resource.allocate(4, alignof(uint8_t)));
        if (construction == 4) return IoBuffer{ std::span<uint8_t>{ bytes, 4 }, &resource };
        return IoBuffer{ bytes, 4, &resource };
    };
    {
        IoBuffer source = makeBuffer();
        source.resize(4);
        std::memcpy(source.data(), "abcd", 4);
        source.reserve(32);
        REQUIRE(resource.allocations == 1);
        REQUIRE(source.asString() == "abcd");
        IoBuffer copy{ source };
        copy.reserve(64);
        REQUIRE(resource.allocations == 2);
        REQUIRE(copy.asString() == "abcd");

        IoBuffer target{ "xy", 2, &ordinary };
        SECTION("move assignment transfers the realloc policy") {
            target = std::move(copy);
            target.reserve(128);
            REQUIRE(resource.allocations == 2);
            REQUIRE(ordinary.deallocations == 1);
            REQUIRE(target.asString() == "abcd");
        }
        SECTION("swap transfers both policies") {
            target.swap(copy);
            target.reserve(128);
            copy.reserve(32);
            REQUIRE(resource.allocations == 2);
            REQUIRE(ordinary.allocations == 2);
            REQUIRE(target.asString() == "abcd");
            REQUIRE(copy.asString() == "xy");
        }
    }
    REQUIRE(resource.deallocations == 2);
    REQUIRE_FALSE(ordinary.invalidDeallocation);
    REQUIRE(ordinary.live.empty());
}

TEST_CASE("IoBuffer wrapper copies select the current default and then retain it", "[IoBuffer, PMR]") {
    using opencmw::IoBuffer;
    const int construction = GENERATE(0, 1, 2, 3, 4, 5, 6);
    CAPTURE(construction);
    TrackingResource             atConstruction;
    TrackingResource             atCopy;
    TrackingResource             later;
    TrackingResource             custom;

    const RestoreDefaultResource restore{ std::pmr::set_default_resource(&atConstruction) };
    std::size_t                  releases = 0;
    {
        struct DerivedThrowingAllocator : opencmw::ThrowingAllocator {
            using opencmw::ThrowingAllocator::ThrowingAllocator;
        } resource{ [&](void *) { ++releases; } };
        std::array<uint8_t, 4> bytes{ 'a', 'b', 'c', 'd' };
        const auto             makeBuffer = [&]() -> IoBuffer {
            if (construction == 1) return IoBuffer{ std::span<uint8_t>{ bytes }, &resource };
            if (construction == 2) return IoBuffer{ bytes.data(), bytes.size(), &resource };
            if (construction == 3) return IoBuffer{ std::span<uint8_t>{ bytes }, static_cast<std::pmr::memory_resource *>(&resource), IoBuffer::ResourcePolicy::copyToDefaultResource };
            if (construction == 4) return IoBuffer{ bytes.data(), bytes.size(), std::pmr::polymorphic_allocator<uint8_t>{ &resource }, IoBuffer::ResourcePolicy::copyToDefaultResource };
            if (construction == 5) {
                auto *owned = static_cast<uint8_t *>(malloc(bytes.size()));
                std::copy(bytes.begin(), bytes.end(), owned);
                return IoBuffer{ owned, bytes.size(), true };
            }
            if (construction == 6) return IoBuffer{ "abcd", 4, &custom, IoBuffer::ResourcePolicy::copyToDefaultResource };
            return IoBuffer{ bytes };
        };
        IoBuffer source = makeBuffer();
        source.set_position(2);
        std::pmr::set_default_resource(&atCopy);
        IoBuffer copy{ source };
        REQUIRE(atCopy.allocations == 1);
        REQUIRE(copy.data() != source.data());
        REQUIRE(copy.position() == 2);
        std::pmr::set_default_resource(&later);
        IoBuffer copyOfCopy{ copy };
        IoBuffer secondCopy{ source };
        REQUIRE(atConstruction.allocations == 0);
        REQUIRE(atCopy.allocations == 2);
        REQUIRE(later.allocations == 1);
        copy.reserve(32);
        REQUIRE(atCopy.allocations == 3);
        REQUIRE(copy.asString() == "abcd");
        REQUIRE(copyOfCopy.asString() == "abcd");
        REQUIRE(secondCopy.asString() == "abcd");
        if (construction == 6) {
            source.reserve(32);
            REQUIRE(custom.allocations == 2);
            REQUIRE(source.asString() == "abcd");
            REQUIRE(atCopy.allocations == 3);
            REQUIRE(later.allocations == 1);
        }
    }
    REQUIRE(releases == (construction >= 1 && construction <= 4 ? 1 : 0));
    REQUIRE_FALSE(atCopy.invalidDeallocation);
    REQUIRE_FALSE(later.invalidDeallocation);
    REQUIRE_FALSE(custom.invalidDeallocation);
    REQUIRE(atCopy.live.empty());
    REQUIRE(later.live.empty());
    REQUIRE(custom.live.empty());
}

TEST_CASE("Empty IoBuffer copies recheck the default for built-in resources that cannot allocate", "[IoBuffer, PMR]") {
    using opencmw::IoBuffer;
    auto *const                  initial = GENERATE(as<std::pmr::memory_resource *>{}, std::pmr::null_memory_resource(), opencmw::ThrowingAllocator::defaultOwning(), opencmw::ThrowingAllocator::defaultNonOwning());
    TrackingResource             later;
    const RestoreDefaultResource restore{ std::pmr::set_default_resource(initial) };
    const IoBuffer               wrapped{ std::span<uint8_t>{} };
    const IoBuffer               first{ wrapped };

    std::pmr::set_default_resource(&later);
    IoBuffer second{ first };
    second.put(42);
    REQUIRE(later.allocations == 1);
    REQUIRE(second.get<int>() == 42);
}

TEST_CASE("Empty IoBuffer copies keep a custom PMR default and resize without realloc", "[IoBuffer, PMR]") {
    using opencmw::IoBuffer;
    CountingReallocator          custom;
    const RestoreDefaultResource restore{ std::pmr::set_default_resource(&custom) };
    const IoBuffer               wrapped{ std::span<uint8_t>{} };
    const IoBuffer               first{ wrapped };

    std::pmr::set_default_resource(std::pmr::new_delete_resource());
    IoBuffer second{ first };
    second.reserve(4);
    REQUIRE(custom.allocations == 1);
    second.reserve(8);
    REQUIRE(custom.allocations == 2);
    REQUIRE(custom.deallocations == 1);
}

TEST_CASE("IoBuffer explicit same-resource policy disables realloc", "[IoBuffer, PMR]") {
    using opencmw::IoBuffer;
    CountingReallocator resource;
    {
        IoBuffer source{ "abcd", 4, &resource, IoBuffer::ResourcePolicy::sameResource };
        source.reserve(32);
        REQUIRE(resource.allocations == 2);
        IoBuffer copy{ source };
        copy.reserve(64);
        REQUIRE(resource.allocations == 4);
        REQUIRE(source.asString() == "abcd");
        REQUIRE(copy.asString() == "abcd");
    }
    REQUIRE(resource.deallocations == 4);
}

TEST_CASE("IoBuffer test as String", "[IoBuffer, String]") {
    using namespace std::literals;
    using namespace std::string_literals;
    {
        opencmw::debug::Timer timer("IoBuffer PMR", 30);
        opencmw::IoBuffer     buffer;
        REQUIRE(buffer.asString() == ""sv);
        buffer.put("asdf");
        REQUIRE(buffer.asString() == "\05\00\00\00asdf\00"sv);
        REQUIRE(buffer.asString(1) == "\00\00\00asdf\00"sv);
        REQUIRE_THROWS_AS(buffer.asString(10), std::out_of_range);
        REQUIRE_THROWS_AS(buffer.asString(4, 6), std::out_of_range);
        buffer.put(42);
        REQUIRE(buffer.asString(9, 4) == "\x2a\00\00\00"sv);
    }
}

TEST_CASE("IoBuffer wrap", "[IoBuffer, PMR]") {
    using namespace std::literals;
    {
        opencmw::debug::Timer   timer("IoBuffer PMR", 30);
        std::array<uint8_t, 11> data{ 3, 0, 0, 0, 'a', 'b', 'c', 254, 0, 0, 0 };
        opencmw::IoBuffer       buffer{ data };
        REQUIRE(buffer.size() == 11);
        REQUIRE(buffer.position() == 0);
        REQUIRE(buffer.getArray<uint8_t>()[1] == 'b');
        REQUIRE(buffer.position() == 7);
        REQUIRE(buffer.get<int>() == 254);
        REQUIRE(buffer.position() == 11);
    }
    {
        opencmw::debug::Timer   timer("IoBuffer PMR", 30);
        std::array<uint8_t, 11> dataArray{ 3, 0, 0, 0, 'a', 'b', 'c', 254, 0, 0, 0 };
        auto                   *data = reinterpret_cast<uint8_t *>(malloc(11));
        std::copy(dataArray.begin(), dataArray.end(), data);
        opencmw::IoBuffer buffer{ data, 11, true };
        REQUIRE(buffer.size() == 11);
        REQUIRE(buffer.position() == 0);
        REQUIRE(buffer.getArray<uint8_t>()[1] == 'b');
        REQUIRE(buffer.position() == 7);
        REQUIRE(buffer.get<int>() == 254);
        REQUIRE(buffer.position() == 11);
    }
}
#pragma clang diagnostic pop

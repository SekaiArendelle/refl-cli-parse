include(CheckCXXSourceCompiles)
block()
    set(CMAKE_CXX_STANDARD 26)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
    string(APPEND CMAKE_REQUIRED_FLAGS " -freflection -fno-exceptions")
    check_cxx_source_compiles([=[
        #include <meta>
        struct Sample { [[=42]] int field; };
        int main() {
            constexpr auto m = ^^Sample::field;
            static_assert(std::meta::annotations_of(m).size() == 1);
            Sample s{};
            return s.[:m:];
        }
    ]=] REFL_CLI_HAS_REFLECTION)
    if(NOT REFL_CLI_HAS_REFLECTION)
        message(FATAL_ERROR "C++26 reflection and annotations required. Try GCC 16 with -freflection.")
    endif()
endblock()

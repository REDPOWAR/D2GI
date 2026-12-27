#ifndef D2GI_D2GI_STRING_NULL_DELIMITED_STRING_READER_H_
#define D2GI_D2GI_STRING_NULL_DELIMITED_STRING_READER_H_

#include <cstddef>
#include <string>

namespace d2gi::string {

template <typename CharT>
class NullDelimitedStringReader
{
  public:
    using size_t = std::size_t;
    template <typename T>
    using char_traits = std::char_traits<T>;

    NullDelimitedStringReader(const CharT* buffer) : cursor_(buffer) {
    }

    const CharT* GetString(size_t* current_string_length_receiver = nullptr) {
        if (*cursor_ == 0) {
            if (current_string_length_receiver != nullptr)
                *current_string_length_receiver = 0;
            return nullptr;
        }

        const CharT* current_string = cursor_;
        const size_t current_string_length = char_traits<CharT>::length(current_string);
        cursor_ += current_string_length + 1;

        if (current_string_length_receiver != nullptr)
            *current_string_length_receiver = current_string_length;

        return current_string;
    }

  private:
    const CharT* cursor_;
};

}

#endif


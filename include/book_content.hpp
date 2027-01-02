#pragma once
#include <cstddef>
#include <string>
#include <vector>
namespace mc {
// Observed read-only content: text projected from the server's actual
// component (prefer filtered text where present), no action execution.
struct BookContent {
    bool written=false,truncated=false;
    std::string title,author;
    std::vector<std::string> pages;
    bool editable=false; // actual raw writable text, no filter/truncation
    bool bounded() const {
        if(title.size()>128||author.size()>512||pages.size()>100||(editable&&(written||truncated)))return false;
        size_t bytes=title.size()+author.size();
        for(const auto& page:pages){if(page.size()>3072)return false;bytes+=page.size();if(bytes>32768)return false;}
        return true;
    }
    bool operator==(const BookContent& other)const{return written==other.written&&truncated==other.truncated&&editable==other.editable&&title==other.title&&author==other.author&&pages==other.pages;}
};
}

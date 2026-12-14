#pragma once
#include <string>
namespace dagflow {
// Strict UTF-8, excluding embedded NUL; reject overlongs, surrogates and >U+10FFFF.
inline bool validUtf8(const std::string& s) {
    for(std::size_t i=0;i<s.size();) {
        const auto a=static_cast<unsigned char>(s[i++]);
        if(a==0)return false;
        if(a<0x80)continue;
        int count=0;unsigned char low=0x80,high=0xBF;
        if(a>=0xC2&&a<=0xDF)count=1;
        else if(a>=0xE0&&a<=0xEF){count=2;if(a==0xE0)low=0xA0;if(a==0xED)high=0x9F;}
        else if(a>=0xF0&&a<=0xF4){count=3;if(a==0xF0)low=0x90;if(a==0xF4)high=0x8F;}
        else return false;
        if(s.size()-i<static_cast<std::size_t>(count))return false;
        for(int j=0;j<count;++j){const auto b=static_cast<unsigned char>(s[i++]);if(b<(j?0x80:low)||b>(j?0xBF:high))return false;}
    }
    return true;
}
inline bool validTaskText(const std::string& s) {
    return s.find_first_not_of(" \t\r\n")!=std::string::npos&&s.find_first_of("\r\n")==std::string::npos&&validUtf8(s);
}
}

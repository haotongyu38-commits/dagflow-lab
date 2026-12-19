#pragma once
#include <string>
namespace dagflow {
// Strict UTF-8, excluding embedded NUL; reject overlongs, surrogates and >U+10FFFF.
inline bool validUtf8(const std::string& s) {
    for(std::size_t i=0;i<s.size();) {
        const auto a=static_cast<unsigned char>(s[i++]);
        if(a==0)return false;  // 内嵌 NUL 拒绝
        if(a<0x80)continue;  // ASCII 直接跳过
        int count=0;unsigned char low=0x80,high=0xBF;
        if(a>=0xC2&&a<=0xDF)count=1;  // 两字节
        else if(a>=0xE0&&a<=0xEF){count=2;if(a==0xE0)low=0xA0;if(a==0xED)high=0x9F;}  // 三字节，排除过长与代理项
        else if(a>=0xF0&&a<=0xF4){count=3;if(a==0xF0)low=0x90;if(a==0xF4)high=0x8F;}  // 四字节，不超过 U+10FFFF
        else return false;  // 非法首字节
        if(s.size()-i<static_cast<std::size_t>(count))return false;  // 后续字节不够
        for(int j=0;j<count;++j){const auto b=static_cast<unsigned char>(s[i++]);if(b<(j?0x80:low)||b>(j?0xBF:high))return false;}
    }
    return true;
}
inline bool validTaskText(const std::string& s) {
    return s.find_first_not_of(" \t\r\n")!=std::string::npos&&s.find_first_of("\r\n")==std::string::npos&&validUtf8(s);  // 非空白且不含换行
}
}

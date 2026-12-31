#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include <sstream>
#include <stdexcept>
#include <cstdint>

namespace jz {
using std::string;
using std::vector;
using std::to_string;

// 资源及存档统一为 UTF-8。地图以汉字格计，只有屏幕以半角列计。
inline string trim(const string& s) {
    auto a=s.find_first_not_of(" \t\r\n");
    if (a==string::npos) return "";
    return s.substr(a, s.find_last_not_of(" \t\r\n")-a+1);
}
inline vector<string> split(const string& s, char sep) {
    vector<string> parts;
    std::istringstream in(s);
    string p;
    while(std::getline(in,p,sep)) parts.push_back(p);
    if(!s.empty() && s.back()==sep) parts.emplace_back();
    return parts;
}
inline void replaceAll(string& s,const string& key,const string& sub) {
    size_t pos=0;
    while ((pos=s.find(key,pos))!=string::npos) {
        s.replace(pos,key.size(),sub); pos+=sub.size();
    }
}
inline char32_t nextChar(const string& s, size_t& i) {
    auto c=static_cast<unsigned char>(s.at(i++));
    if (c<128) return c;
    int n=c>=0xf0?3:c>=0xe0?2:1;
    if(c<0xc2 || c>0xf4 || s.size()-i < size_t(n)) return 0xfffd;
    char32_t ch=c & (0x3f>>n);
    for(int j=0;j<n;j++) {
        auto d=static_cast<unsigned char>(s[i]);
        if((d&0xc0)!=0x80) return 0xfffd;
        ch=(ch<<6)|(d&63); ++i;
    }
    if((n==2&&ch<0x800)||(n==3&&ch<0x10000)||(ch>=0xd800&&ch<=0xdfff)||ch>0x10ffff) return 0xfffd;
    return ch;
}
inline string utf8(char32_t cp) {
    if(cp<128) return string(1,char(cp));
    string s;
    if(cp>0xffff) {
        s+=char(0xf0|(cp>>18));
        s+=char(0x80|((cp>>12)&63));
    } else if(cp>=0x800) s+=char(0xe0|(cp>>12));
    if(cp>=0x800) s+=char(0x80|((cp>>6)&63));
    else s+=char(0xc0|(cp>>6));
    s+=char(0x80|(cp&63));
    return s;
}
inline vector<string> glyphs(const string& s) {
    vector<string> out;
    for(size_t i=0;i<s.size();) out.push_back(utf8(nextChar(s,i)));
    return out;
}
inline int columns(char32_t ch) {
    return (ch>=0x1100 && ch<=0x115f) || (ch>=0x2e80 && ch<=0xa4cf) ||
           (ch>=0xac00 && ch<=0xd7a3) || (ch>=0xf900 && ch<=0xfaff) ||
           (ch>=0xfe10 && ch<=0xfe6f) || (ch>=0xff01 && ch<=0xff60) ||
           (ch>=0xffe0 && ch<=0xffe6) || (ch>=0x1f300 && ch<=0x1faff) ||
           (ch>=0x20000 && ch<=0x3fffd) ? 2 : 1;
}
inline int width(const string& s) {
    int n=0;
    for(size_t i=0;i<s.size();) n+=columns(nextChar(s,i));
    return n;
}
inline string clip(const string& s,int limit) {
    int used=0;
    for(size_t i=0;i<s.size();) {
        size_t prev=i;
        used+=columns(nextChar(s,i));
        if(used>limit) return s.substr(0,prev);
    }
    return s;
}
inline vector<string> wrap(const string& s, int limit) {
    vector<string> lines;
    string row;
    int n=0;
    for(size_t i=0;i<s.size();) {
        auto ch=nextChar(s,i);
        if (ch=='|' || ch=='\n') { lines.push_back(row); row.clear(); n=0; continue; }
        int size=columns(ch);
        if(n+size>limit) {
            // 避免将句号、引号等单独挤到下一行
            string tail;
            if(!row.empty() && string("，。！？、：）】”").find(utf8(ch))!=string::npos) {
                auto g=glyphs(row);
                tail=g.back();
                row.resize(row.size()-tail.size());
            }
            lines.push_back(row); row=tail; n=width(tail);
        }
        row+=utf8(ch); n+=size;
    }
    if(!row.empty() || lines.empty()) lines.push_back(row);
    return lines;
}
inline bool validText(const string& s) {
    for(size_t i=0;i<s.size();) {
        char32_t c=nextChar(s,i);
        if(c<32 || (c>=127 && c<160) || c==0xfffd || (c>=0x202a&&c<=0x202e)) return false;
    }
    return true;
}
inline bool validName(const string& s) {
    if(trim(s).empty() || width(s)>12 || !validText(s)) return false;
    for(size_t i=0;i<s.size();) {
        char32_t c=nextChar(s,i);
        if(!(c>=0x3400&&c<=0x9fff) && !(c>='0'&&c<='9') &&
           !(c>='A'&&c<='Z') && !(c>='a'&&c<='z') && c!=0xb7) return false;
    }
    return true;
}
} // namespace jz

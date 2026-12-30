#include "../Source/Locale.h"
#include <iostream>
#include <set>
using namespace aura::locale;
int main(){
 if(parse("ru")!=Language::ru || parse("en")!=Language::en || parse("invalid")!=Language::en || parse("")!=Language::en) return 1;
 std::set<std::string_view> keys;
 for(auto p:dictionary){if(p.en.empty()||p.ru.empty()||!keys.insert(p.en).second||text(Language::en,p.en)!=p.en||text(Language::ru,p.en)!=p.ru)return 2;}
 if(text(Language::ru,"ANALYZE")!="АНАЛИЗ"||text(Language::ru,"CONTINUE")!="ПРОДОЛЖИТЬ"||text(Language::ru,"unknown")!="unknown")return 3;
 for(auto l:{Language::en,Language::ru})if(parse(code(l))!=l)return 4;
 std::cout<<"PASS locale dictionary: "<<keys.size()<<" keys, UTF-8, language round trip, default and unknown keys\n";
}

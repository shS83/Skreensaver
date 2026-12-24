#include "../src/milk_compat.h"
#include <cassert>
#include <iostream>
#include <iterator>
int main() {
    for (const char *nl: {"\n","\r\n"}) {
        std::string data=std::string("per_pixel_1=above(Treb,t")+nl+"per_pixel_2=reb_Att);";
        assert(Milk::repairLegacyCode(data));
        assert(data=="per_pixel_1=above(Treb,treb_Att);");
        assert(!Milk::repairLegacyCode(data));
    }
    std::string s="comp_1=x*+saturate(y)*+saturate(z)";
    assert(Milk::repairLegacyCode(s));
    assert(s=="comp_1=x*saturate(y)*saturate(z)");
    if (std::cin.peek()!=EOF) {
        std::string text(std::istreambuf_iterator<char>{std::cin},{});
        assert(Milk::repairLegacyCode(text));
        assert(text.find("above(Treb,treb_Att)")!=std::string::npos);
        assert(text.find("*+saturate(")==std::string::npos);
        assert(!Milk::repairLegacyCode(text));
    }
}
